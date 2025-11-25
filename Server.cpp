#include "Server.h"

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/in.h>

static bool setNonBlockingSocket(int fd)
{
	// retrieve current flags of fd
	int flags = fcntl(fd, F_GETFL, 0);
	if (flags == -1) return false;
	// ensure non blocking bit in flags is set to be non blocking
	flags |= O_NONBLOCK;
	return (fcntl(fd, F_SETFL, flags) != -1);
}

// need to add listening fd to epoll monitored fd
Server::Server(int portNum)
{
	if (!setupListenSocket(portNum)) return;

	epollInstanceFd_ = epoll_create1(0);
	addFdToMonitor(listenFd_, EPOLLIN|EPOLLHUP|EPOLLET);

	// std::cout << "Server listening on port: "<< portNum << endl;
}

Server::~Server()
{
	close(listenFd_);
	close(epollInstanceFd_);
}

bool Server::setupListenSocket(int portNum)
{
	// default protocol for SOCK_STREAM is TCP. 0 chose for us automatically
	listenFd_ = socket(AF_INET, SOCK_STREAM, 0);
	if (!setNonBlockingSocket(listenFd_))
	{
		close(listenFd_);
		listenFd_ = -1;
		return;
	}

	int opt = 1;
	setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

	sockaddr_in addr{};
	addr.sin_family = AF_INET; // ipv4
	addr.sin_addr.s_addr = INADDR_ANY; // listen on all interface
	addr.sin_port = htons(portNum);

	bind(listenFd_, (sockaddr*) &addr, sizeof(addr));
	listen(listenFd_, SOMAXCONN);
}

void Server::acceptClients()
{
	while (true)
	{
		// client addr not needed unless we want it for logging etc
		int clientFd = accept(listenFd_, nullptr, nullptr);
		if (clientFd == -1)
		{
			if (errno == EAGAIN) break; // queue is already empty
			continue;
		}

		setNonBlockingSocket(clientFd);

		addFdToMonitor(clientFd, EPOLLIN|EPOLLHUP|EPOLLET);
	}
}

void Server::addFdToMonitor(int fd, uint32_t events)
{
	epoll_event ev{};
	ev.events = events;
	ev.data.fd = fd;

	epoll_ctl(epollInstanceFd_, EPOLL_CTL_ADD, fd, &ev);
}

void Server::modifyMonitoredFd(int fd, uint32_t events)
{
	epoll_event ev{};
	ev.events = events;
	ev.data.fd = fd;

	epoll_ctl(epollInstanceFd_, EPOLL_CTL_MOD, fd, &ev);
}

void Server::deleteMonitoredFd(int fd)
{
	epoll_ctl(epollInstanceFd_, EPOLL_CTL_DEL, fd, nullptr);
	close(fd);
}

void Server::run()
{
	epoll_event events[MAX_EVENTS];
	while (true)
	{
		int numOfFdReady = epoll_wait(epollInstanceFd_, events, MAX_EVENTS, -1);

		for (int idx=0; idx<numOfFdReady; ++idx)
		{
			int clientFd = events[idx].data.fd;
			uint32_t ev = events[idx].events;

			if (clientFd == listenFd_)
			{
				acceptClients();
				continue;
			}

			// bitwise comparison with socket hangup
			if (ev & EPOLLHUP)
			{
				deleteMonitoredFd(clientFd);
				continue;
			}
			if (ev & EPOLLIN)
			{
				handleRead();
			}
			if (ev & EPOLLOUT)
			{
				handleWrite();
			}

		}
	}
}



