#pragma once
#define Linux

#ifdef Windows 
/* 

*************************************** OS DEFINITION ******************************************* ***********************/

#define WIN32_LEAN_AND_MEAN
#include <WinSock2.h>
#include <WS2tcpip.h>
#include <winsock.h>
#endif
#ifdef Linux

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h> 
#endif
/*****************************************  COMMON INCLUDES  ******************************************* **********************/
#include <iostream>
#include <stdint.h>
#include <string>
#include <cstring> // For memset()
#include <vector>  // For memory safe programming.
//@todo include the conversion libraries for unicode ascii multibyte conversions to be used by the protocol driver.


namespace UTCPUDP
{
  const int g_MaxPacketSize = 8192;

#ifdef linux  
  typedef int SocketHandle;
#endif

#ifdef Windows  
  typedef SOCKET SocketHandle;
#endif
  enum SocketOption
	{
		TCP_NoDelay, //TRUE = disable nagle's algorithm
		IPV6_Only, //TRUE = Only ipv6 can connect. FALSE = ipv4 and ipv6 can both connect.
	};
  enum TCPUDP
	{
		Other,
		TCP,
		UDP
	};
  enum UResult
	{
		P_Success,
		P_GenericError
	};	
  
  enum PacketType : uint16_t
	{
		PT_Invalid,
		PT_ChatMessage,
		PT_IntegerArray
	};
  enum IPVersion
	{
		Unknown,
		IPv4,
		IPv6
	};

  	class IPEndpoint
	{
	public:
		IPEndpoint(const char * ip, unsigned short port);
		IPEndpoint(sockaddr * addr);
		IPVersion GetIPVersion();
		std::vector<uint8_t> GetIPBytes();
		std::string GetHostname();
		std::string GetIPString();
		unsigned short GetPort();
		sockaddr_in GetSockaddrIPv4();
		sockaddr_in6 GetSockaddrIPv6();
		void Print();
	private:
		IPVersion ipversion = IPVersion::Unknown;
		std::string hostname = "";
		std::string ip_string = "";
		std::vector<uint8_t> ip_bytes;
		unsigned short port = 0;
	};

  class Packet
	{
	public:
		Packet(PacketType packetType = PacketType::PT_Invalid);
		PacketType GetPacketType();
		void AssignPacketType(PacketType packetType);

		void Clear();
		void Append(const void * data, uint32_t size);
		void SendTcp(const void* data, uint32_t size);
		Packet& operator << (uint32_t data);
		Packet& operator >> (uint32_t & data);

		Packet & operator << (const std::string & data);
		Packet & operator >> (std::string & data);

		uint32_t extractionOffset = 0;
		std::vector<char> buffer;
	};


  class Network
	{
	public:
		static bool Initialize();
		static void Shutdown();
	};

  class Socket
	{
	public:
		Socket(	IPVersion ipversion = IPVersion::IPv4,
				SocketHandle handle = INVALID_SOCKET);
		UResult Create();
		UResult Close();
		UResult Bind(IPEndpoint endpoint);
		UResult Listen(IPEndpoint endpoint, int backlog = 5);
		UResult Accept(Socket & outSocket);
		UResult Connect(IPEndpoint endpoint);
		UResult Send(const void * data, int numberOfBytes, int & bytesSent);
		UResult Recv(void * destination, int numberOfBytes, int & bytesReceived);
		UResult SendAll(const void * data, int numberOfBytes);
		UResult RecvAll(void * destination, int numberOfBytes);
		UResult Send(Packet & packet);
		UResult Recv(Packet & packet);
		SocketHandle GetHandle();
		IPVersion GetIPVersion();
		void SetUDP(bool EnableUDP);
		TCPUDP GetProtocol();

	private:
		UResult SetSocketOption(SocketOption option, BOOL value, TCPUDP protocol);
		IPVersion ipversion = IPVersion::IPv4;
		SocketHandle handle = INVALID_SOCKET;
		TCPUDP protocolType = TCPUDP::TCP;
		
	};


}
