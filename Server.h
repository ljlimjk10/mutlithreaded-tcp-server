#pragma once
#include <cstdint>

class Server {
public:
	explicit Server(int portNum);

	void run();

	~Server();

private:
	int listenFd_;
	int epollInstanceFd_;
	constexpr int MAX_EVENTS{64};


	bool setupListenSocket(int portNum);

	void acceptClients();

	/*
	from linux man
	struct epoll_event {
		uint32_t      events;  /* Epoll events (bitmask repr)
		epoll_data_t  data;    /* User data variable
	};
	*/
	void addFdToMonitor(int fd, uint32_t events);

	void modifyMonitoredFd(int fd, uint32_t events);

	void deleteMonitoredFd(int fd);

	void handleRead();

	void handleWrite();

};
