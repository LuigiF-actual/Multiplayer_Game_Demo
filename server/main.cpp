
#include <string>
#include <iostream>

#include "asio.hpp"

#include "Includes/TCPServer.hpp"
#include "Includes/UDPServer.hpp"

void getServerPorts(int& t_Port)
{
	std::cout << "Please Enter a number to be served as the server port try to pick a big number 10'000 - 64'000 \n";
	std::cout << "Port number: ";
	std::cin >> t_Port;
}

int main()
{
	int serverPort;
	getServerPorts(serverPort);

	std::cout << "Starting Server!\n";
	std::cout << "Port: " << serverPort << "\n";
	
	asio::io_context mainContext;
	tcp_server tcpHandler{mainContext, serverPort};
	UdpConnection udpConn{mainContext, serverPort};
	tcpHandler.setPlayerRemovedCallback([&udpConn](int id) { udpConn.removePlayer(id); });

	mainContext.run();

}
