#pragma once

#include <memory>
#include <string>

#include <asio/io_context.hpp>
#include <asio/ip/tcp.hpp>

class GameEndpointStore;

class HttpLoginProxy {
public:
	HttpLoginProxy(asio::io_context& io,
				   const asio::ip::tcp::endpoint& listenEndpoint,
				   const std::string& upstreamUrl,
				   int rewritePort,
				   GameEndpointStore& endpointStore,
				   bool insecureSsl = false);

	void start();

private:
	void doAccept();

	struct Session;
	friend struct Session;

private:
	asio::io_context& _io;
	asio::ip::tcp::acceptor _acceptor;

	std::string _upstreamUrl;
	int _rewritePort;
	GameEndpointStore& _endpointStore;
	bool _insecureSsl = false;
};
