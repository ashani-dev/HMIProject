#include "NetSocket.h"
#include <assert.h>
#include <iostream>

UTCPUDP::Connection::Connection(Socket socket, IPEndpoint endpoint)
{
} 
namespace UTCPUDP
{
	IPEndpoint::IPEndpoint(const char * ip, unsigned short port)
	{
		this->port = port;

		//IPv4
		in_addr addr; //location to store the ipv4 address
		int result = inet_pton(AF_INET, ip, &addr); //@todo change to linux command.

		if (result == 1)
		{
			if (addr.S_un.S_addr != INADDR_NONE)
			{
				ip_string = ip;
				hostname = ip;

				ip_bytes.resize(sizeof(ULONG));
				memcpy(&ip_bytes[0], &addr.S_un.S_addr, sizeof(ULONG));

				ipversion = IPVersion::IPv4;
				return;
			}
		}

		//Attempt to resolve hostname to ipv4 address
		addrinfo hints = {}; //hints will filter the results we get back for getaddrinfo
		hints.ai_family = AF_INET; //ipv4 addresses only
		addrinfo * hostinfo = nullptr;
		result = getaddrinfo(ip, NULL, &hints, &hostinfo);
		if (result == 0)
		{
			sockaddr_in * host_addr = reinterpret_cast<sockaddr_in*>(hostinfo->ai_addr);

			ip_string.resize(16);
			inet_ntop(AF_INET, &host_addr->sin_addr, &ip_string[0], 16);

			hostname = ip;

			ULONG ip_long = host_addr->sin_addr.S_un.S_addr; //get ip address as unsigned long
			ip_bytes.resize(sizeof(ULONG)); 
			memcpy(&ip_bytes[0], &ip_long, sizeof(ULONG)); //copy bytes into our array of bytes representing ip address

			ipversion = IPVersion::IPv4;

			freeaddrinfo(hostinfo); //memory cleanup from getaddrinfo call
			return;
		}

		//IPv6
		in6_addr addr6; //location to store the ipv6 address
		result = inet_pton(AF_INET6, ip, &addr6);

		if (result == 1)
		{
			ip_string = ip;
			hostname = ip;

			ip_bytes.resize(16);
			memcpy(&ip_bytes[0], &addr6.u, 16);

			ipversion = IPVersion::IPv6;
			return;
		}

		//Attempt to resolve hostname to ipv6 address
		addrinfo hintsv6 = {}; //hints will filter the results we get back for getaddrinfo
		hintsv6.ai_family = AF_INET6; //ipv6 addresses only
		addrinfo * hostinfov6 = nullptr;
		result = getaddrinfo(ip, NULL, &hintsv6, &hostinfov6);
		if (result == 0)
		{
			sockaddr_in6 * host_addr = reinterpret_cast<sockaddr_in6*>(hostinfov6->ai_addr);

			ip_string.resize(46);
			inet_ntop(AF_INET6, &host_addr->sin6_addr, &ip_string[0], 46);

			hostname = ip;

			ip_bytes.resize(16);
			memcpy(&ip_bytes[0], &host_addr->sin6_addr, 16); //copy bytes into our array of bytes representing ip address

			ipversion = IPVersion::IPv6;

			freeaddrinfo(hostinfov6); // [Fixed 2019-04-30] - had wrong variable name
			return;
		}

	}

	IPEndpoint::IPEndpoint(sockaddr * addr)
	{
		assert(addr->sa_family == AF_INET || addr->sa_family == AF_INET6);
		if (addr->sa_family == AF_INET) //IPv4
		{
			sockaddr_in * addrv4 = reinterpret_cast<sockaddr_in*>(addr);
			ipversion = IPVersion::IPv4;
			port = ntohs(addrv4->sin_port);
			ip_bytes.resize(sizeof(ULONG));
			memcpy(&ip_bytes[0], &addrv4->sin_addr, sizeof(ULONG));
			ip_string.resize(16);
			inet_ntop(AF_INET, &addrv4->sin_addr, &ip_string[0], 16);
			hostname = ip_string;
		}
		else //IPv6
		{
			sockaddr_in6 * addrv6 = reinterpret_cast<sockaddr_in6*>(addr);
			ipversion = IPVersion::IPv6;
			port = ntohs(addrv6->sin6_port);
			ip_bytes.resize(16);
			memcpy(&ip_bytes[0], &addrv6->sin6_addr, 16);
			ip_string.resize(46);
			inet_ntop(AF_INET6, &addrv6->sin6_addr, &ip_string[0], 46);
			hostname = ip_string;
		}
		
	}

	IPVersion IPEndpoint::GetIPVersion()
	{
		return ipversion;
	}
	std::vector<uint8_t> IPEndpoint::GetIPBytes()
	{
		return ip_bytes;
	}
	std::string IPEndpoint::GetHostname()
	{
		return hostname;
	}
	std::string IPEndpoint::GetIPString()
	{
		return ip_string;
	}
	unsigned short IPEndpoint::GetPort()
	{
		return port;
	}
	sockaddr_in IPEndpoint::GetSockaddrIPv4()
	{
		assert(ipversion == IPVersion::IPv4);
		sockaddr_in addr = {};
		addr.sin_family = AF_INET;
		memcpy(&addr.sin_addr, &ip_bytes[0], sizeof(ULONG));
		addr.sin_port = htons(port);
		return addr;
	}

	sockaddr_in6 IPEndpoint::GetSockaddrIPv6()
	{
		assert(ipversion == IPVersion::IPv6);
		sockaddr_in6 addr = {};
		addr.sin6_family = AF_INET6;
		memcpy(&addr.sin6_addr, &ip_bytes[0], 16);
		addr.sin6_port = htons(port);
		return addr;
	}

	void IPEndpoint::Print()
	{
		switch (ipversion)
		{
		case IPVersion::IPv4:
			std::cout << "IP Version: IPv4" << std::endl;
			break;
		case IPVersion::IPv6:
			std::cout << "IP Version: IPv6" << std::endl;
			break;
		default:
			std::cout << "IP Version: Unknown" << std::endl;
		}
		std::cout << "Hostname: " << hostname << std::endl;
		std::cout << "IP: " << ip_string << std::endl;
		std::cout << "Port: " << port << std::endl;
		std::cout << "IP bytes..." << std::endl;
		for (auto & digit : ip_bytes)
		{
			std::cout << (int)digit << std::endl;
		}
	}
}





bool UTCPUDP::Network::Initialize()
{
	WSADATA wsadata;
	int result = WSAStartup(MAKEWORD(2, 2), &wsadata);
	if (result != 0) //If winsock API failed to start up
	{
		std::cerr << "Failed to start up the winsock API." << std::endl;
		return false;
	}

	if (LOBYTE(wsadata.wVersion) != 2 || HIBYTE(wsadata.wVersion) != 2) //If version received does not match version requested (2.2)
	{
		std::cerr << "Could not find a usable version of the winsock api dll." << std::endl;
		return false;
	}

	return true;
}

void UTCPUDP::Network::Shutdown()
{
	WSACleanup();
}



namespace UTCPUDP
{
	Packet::Packet(PacketType packetType)
	{
		Clear();
		AssignPacketType(packetType);
	}

	PacketType Packet::GetPacketType()
	{
		PacketType * packetTypePtr = reinterpret_cast<PacketType*>(&buffer[0]);
		return static_cast<PacketType>(ntohs(*packetTypePtr));
	}

	void Packet::AssignPacketType(PacketType packetType)
	{
		PacketType * packetTypePtr = reinterpret_cast<PacketType*>(&buffer[0]);
		*packetTypePtr = static_cast<PacketType>(htons(packetType));
	}

	void Packet::Clear()
	{
		buffer.resize(sizeof(PacketType));
		AssignPacketType(PacketType::PT_Invalid);
		extractionOffset = sizeof(PacketType);
	}

	void Packet::Append(const void * data, uint32_t size)
	{
		if ((buffer.size() + size) > UTCPUDP::g_MaxPacketSize)
			throw PacketException("[Packet::Append(const void*, uint32_t)] - Packet size exceeded max packet size.");

		buffer.insert(buffer.end(), (char*)data, (char*)data + size);
	}
	void Packet::SendTcp(const void* data, uint32_t size)
	{
		if ((buffer.size() + size) > UTCPUDP::g_MaxPacketSize)
			throw PacketException("[Packet::Append(const void*, uint32_t)] - Packet size exceeded max packet size.");

		buffer.insert(buffer.end(), (char*)data, (char*)data + size);
	}


	Packet & Packet::operator<<(uint32_t data)
	{
		data = htonl(data);
		Append(&data, sizeof(uint32_t));
		return *this;
	}

	Packet & Packet::operator>>(uint32_t & data)
	{
		if ((extractionOffset + sizeof(uint32_t)) > buffer.size())
			throw PacketException("[Packet::operator >>(uint32_t &)] - Extraction offset exceeded buffer size.");

		data = *reinterpret_cast<uint32_t*>(&buffer[extractionOffset]);
		data = ntohl(data);
		extractionOffset += sizeof(uint32_t);
		return *this;
	}
	Packet & Packet::operator<<(const std::string & data)
	{
		*this << (uint32_t)data.size();
		Append(data.data(), data.size());
		return *this;
	}
	Packet & Packet::operator>>(std::string & data)
	{
		data.clear();

		uint32_t stringSize = 0;
		*this >> stringSize;

		if ((extractionOffset + stringSize) > buffer.size())
			throw PacketException("[Packet::operator >>(std::string &)] - Extraction offset exceeded buffer size.");

		data.resize(stringSize);
		data.assign(&buffer[extractionOffset], stringSize);
		extractionOffset += stringSize;
		return *this;
	}
}

namespace UTCPUDP
{
	Socket::Socket(IPVersion ipversion, SocketHandle handle)
		:ipversion(ipversion), handle(handle)
	{
		assert(ipversion == IPVersion::IPv4 || ipversion == IPVersion::IPv6);
	}

	UResult Socket::Create()
	{
		assert(ipversion == IPVersion::IPv4 || ipversion == IPVersion::IPv6);

		if (handle != INVALID_SOCKET)
		{
			return UResult::P_GenericError;
		}
		// check for TCPUDP set accordingly
		assert(protocolType == TCPUDP::TCP || protocolType == TCPUDP::UDP);
		if (protocolType == TCPUDP::TCP)
			handle = socket((ipversion == IPVersion::IPv4) ? AF_INET : AF_INET6, SOCK_STREAM, IPPROTO_TCP); //attempt to create tcp socket
		else
			handle = socket((ipversion == IPVersion::IPv4) ? AF_INET : AF_INET6, SOCK_DGRAM, IPPROTO_UDP); //attempt to create udp socket
		if (handle == INVALID_SOCKET)
		{
			int error = WSAGetLastError();
			return UResult::P_GenericError;
		}

		if (SetSocketOption(SocketOption::TCP_NoDelay, TRUE,protocolType) != UResult::P_Success)
		{
			return UResult::P_GenericError;
		}

		return UResult::P_Success;
	}

	UResult Socket::Close()
	{
		if (handle == INVALID_SOCKET)
		{
			return UResult::P_GenericError;
		}

		int result = closesocket(handle);
		if (result != 0) //if error occurred while trying to close socket
		{
			int error = WSAGetLastError();
			return UResult::P_GenericError;
		}

		handle = INVALID_SOCKET;
		return UResult::P_Success;
	}

	UResult Socket::Bind(IPEndpoint endpoint)
	{
		assert(ipversion == endpoint.GetIPVersion());

		if (ipversion == IPVersion::IPv4)
		{
			sockaddr_in addr = endpoint.GetSockaddrIPv4();
			int result = bind(handle, (sockaddr*)(&addr), sizeof(sockaddr_in));
			if (result != 0) //if an error occurred
			{
				int error = WSAGetLastError();
				return UResult::P_GenericError;
			}
		}
		else //IPv6
		{
			sockaddr_in6 addr = endpoint.GetSockaddrIPv6();
			int result = bind(handle, (sockaddr*)(&addr), sizeof(sockaddr_in6));
			if (result != 0) //if an error occurred
			{
				int error = WSAGetLastError();
				return UResult::P_GenericError;
			}
		}
		
		return UResult::P_Success;
	}

	UResult Socket::Listen(IPEndpoint endpoint, int backlog)
	{
		if (ipversion == IPVersion::IPv6)
		{
			if (SetSocketOption(SocketOption::IPV6_Only, FALSE, protocolType) != UResult::P_Success)
			{
				return UResult::P_GenericError;
			}
		}


		if (Bind(endpoint) != UResult::P_Success)
		{
			return UResult::P_GenericError;
		}

		int result = listen(handle, backlog);
		if (result != 0) //If an error occurred
		{
			int error = WSAGetLastError();
			return UResult::P_GenericError;
		}

		return UResult::P_Success;
	}

	UResult Socket::Accept(Socket & outSocket)
	{
		assert(ipversion == IPVersion::IPv4 || ipversion == IPVersion::IPv6);

		if (ipversion == IPVersion::IPv4)
		{
			sockaddr_in addr = {};
			int len = sizeof(sockaddr_in);
			SocketHandle acceptedConnectionHandle = accept(handle, (sockaddr*)(&addr), &len);
			if (acceptedConnectionHandle == INVALID_SOCKET)
			{
				int error = WSAGetLastError();
				return UResult::P_GenericError;
			}
			IPEndpoint newConnectionEndpoint((sockaddr*)&addr);
			std::cout << "New connection accepted!" << std::endl;
			newConnectionEndpoint.Print();
			outSocket = Socket(IPVersion::IPv4, acceptedConnectionHandle);
		}
		else //IPv6
		{
			sockaddr_in6 addr = {};
			int len = sizeof(sockaddr_in6);
			SocketHandle acceptedConnectionHandle = accept(handle, (sockaddr*)(&addr), &len);
			if (acceptedConnectionHandle == INVALID_SOCKET)
			{
				int error = WSAGetLastError();
				return UResult::P_GenericError;
			}
			IPEndpoint newConnectionEndpoint((sockaddr*)&addr);
			std::cout << "New connection accepted!" << std::endl;
			newConnectionEndpoint.Print();
			outSocket = Socket(IPVersion::IPv6, acceptedConnectionHandle);
		}
		
		return UResult::P_Success;
	}

	UResult Socket::Connect(IPEndpoint endpoint)
	{
		assert(ipversion == endpoint.GetIPVersion());

		int result = 0;
		if (ipversion == IPVersion::IPv4)
		{
			sockaddr_in addr = endpoint.GetSockaddrIPv4();
			result = connect(handle, (sockaddr*)(&addr), sizeof(sockaddr_in));
		}
		else //IPv6
		{
			sockaddr_in6 addr = endpoint.GetSockaddrIPv6();
			result = connect(handle, (sockaddr*)(&addr), sizeof(sockaddr_in6));
		}
		if (result != 0) //if an error occurred
		{
			int error = WSAGetLastError();
			return UResult::P_GenericError;
		}
		return UResult::P_Success;
	}

	UResult Socket::Send(const void * data, int numberOfBytes, int & bytesSent)
	{
		bytesSent = send(handle, (const char*)data, numberOfBytes, NULL);

		if (bytesSent == SOCKET_ERROR)
		{
			int error = WSAGetLastError();
			return UResult::P_GenericError;
		}

		return UResult::P_Success;
	}

	UResult Socket::Recv(void * destination, int numberOfBytes, int & bytesReceived)
	{
		bytesReceived = recv(handle, (char*)destination, numberOfBytes, NULL);

		if (bytesReceived == 0) //If connection was gracefully closed
		{
			return UResult::P_GenericError;
		}

		if (bytesReceived == SOCKET_ERROR)
		{
			int error = WSAGetLastError();
			return UResult::P_GenericError;
		}

		return UResult::P_Success;
	}

	UResult Socket::SendAll(const void * data, int numberOfBytes)
	{

		int totalBytesSent = 0;

		while (totalBytesSent < numberOfBytes)
		{
			int bytesRemaining = numberOfBytes - totalBytesSent;
			int bytesSent = 0;
			char * bufferOffset = (char*)data + totalBytesSent;
			UResult result = Send(bufferOffset, bytesRemaining, bytesSent);
			if (result != UResult::P_Success)
			{
				return UResult::P_GenericError;
			}
			totalBytesSent += bytesSent;
		}

		return UResult::P_Success;
	}

	UResult Socket::RecvAll(void * destination, int numberOfBytes)
	{
		int totalBytesReceived = 0;

		while (totalBytesReceived < numberOfBytes)
		{
			int bytesRemaining = numberOfBytes - totalBytesReceived;
			int bytesReceived = 0;
			char * bufferOffset = (char*)destination + totalBytesReceived;
			UResult result = Recv(bufferOffset, bytesRemaining, bytesReceived);
			if (result != UResult::P_Success)
			{
				return UResult::P_GenericError;
			}
			totalBytesReceived += bytesReceived;
		}

		return UResult::P_Success;
	}

	UResult Socket::Send(Packet & packet)
	{
		uint16_t encodedPacketSize = htons(packet.buffer.size());
		UResult result = SendAll(&encodedPacketSize, sizeof(uint16_t));
		if (result != UResult::P_Success)
			return UResult::P_GenericError;

		result = SendAll(packet.buffer.data(), packet.buffer.size());
		if (result != UResult::P_Success)
			return UResult::P_GenericError;

		return UResult::P_Success;
	}

	UResult Socket::Recv(Packet & packet)
	{
		packet.Clear();

		uint16_t encodedSize = 0;
		UResult result = RecvAll(&encodedSize, sizeof(uint16_t));
		if (result != UResult::P_Success)
			return UResult::P_GenericError;

		uint16_t bufferSize = ntohs(encodedSize);

		if (bufferSize > UTCPUDP::g_MaxPacketSize)
			return UResult::P_GenericError;

		packet.buffer.resize(bufferSize);
		result = RecvAll(&packet.buffer[0], bufferSize);
		if (result != UResult::P_Success)
			return UResult::P_GenericError;

		return UResult::P_Success;
	}


	SocketHandle Socket::GetHandle()
	{
		return handle;
	}

	IPVersion Socket::GetIPVersion()
	{
		return ipversion;
	}
	UResult Socket::SetSocketOption(SocketOption option, BOOL value,TCPUDP protocol)
	{
		int result = 0;
		switch (protocol) 
		{
			case TCPUDP::TCP:
				//////////////////////////////////// tcp////////////////////////////////////////////////////
				switch (option)
				{
				case SocketOption::TCP_NoDelay:
					result = setsockopt(handle, IPPROTO_TCP, TCP_NODELAY, (const char*)&value, sizeof(value));
					break;
				case SocketOption::IPV6_Only:
					result = setsockopt(handle, IPPROTO_IPV6, IPV6_V6ONLY, (const char*)&value, sizeof(value));
					break;
				default:
					return UResult::P_GenericError;
				}
				break;
			case TCPUDP::UDP:
				///////////////////////////////// udp /////////////////////////////////////////////////////
#if 0

				{
				case SocketOption::TCP_NoDelay:
					result = setsockopt(handle, IPPROTO_UDP, TCP_NODELAY, (const char*)&value, sizeof(value));
					break;
				case SocketOption::IPV6_Only:
					//result = setsockopt(handle, IPPROTO_IPV6, IPV6_V6ONLY, (const char*)&value, sizeof(value));
					//result = setsockopt(handle, IPPROTO_IPV6, IPV6_V6ONLY, (const char*)&value, sizeof(value));
					result = setsockopt(handle, IPPROTO_UDP, TCP_NODELAY, (const char*)&value, sizeof(value));
					break;
				default:
					return UResult::P_GenericError;
				}
#endif
				break;
		}
		
		if (result != 0) //If an error occurred
		{
			int error = WSAGetLastError();
			return UResult::P_GenericError;
		}

		return UResult::P_Success;
	}
	void Socket::SetUDP(bool EnableUDP) 
	{
		if (EnableUDP)
			this->protocolType = TCPUDP::UDP;

		
	}
	TCPUDP Socket::GetProtocol()
	{
		return protocolType;
	}
	
}
