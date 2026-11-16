#include <iostream>

#include "asio.hpp"


int main()
{
	asio::io_context io;
	std::cout << "Hello From server\n";
	asio::steady_timer t(io, asio::chrono::seconds(5));
	t.wait();
	std::cout << "Hellow world again 5 secs in the future!!!\n";

}