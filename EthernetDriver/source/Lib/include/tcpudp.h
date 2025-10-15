#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <vector>
#include <errno.h>
#include <assert.h>
#include <string>

class ClientSocket
/*
constructor: define a new socket object, tcp / udp, ip version, address and connect to the server ip.
sendbytes: send a user defined byte array
sendrecvbytes: send a user defined byte array and wait for response.
callback: return the received data bytewise to the object defining code.
destructor: release all memory and close the connection.

with this construction, the protocol layer may call all tags from same plc without closing the connection. they just need to define the ClientSocket object within a loop which will call all tags in the taglist, the caller needs to define the scope such that clientsocket goes out of scope each time a new ip address is encountered. parallelly calling all plc tags can also be achieved with this lib as we can create a seperate instance of this class and define the calling thread for each different address and call them simultaneously through different ports so there should be a port setting in plc as well. 
*/

{
private:
int sock;
int ipver,tcudp, copybuffer;
char address[40];
//struct sockaddr_in serv_addr;
struct sockaddr_in6 serv_addr6;
struct sockaddr_in serv_addr;
std::string error;
std::vector<char> buffer; 
typedef int (*callback)(char);
callback fcallback;
//int SendBytesNo;

public:
ClientSocket(bool ipv4, bool tcp, int port, char* address, callback cbak);
int SendBytes(char* data, int sendlength);
int SendRecvBytes(char* data, int sendlength, int receivelength);
std::string geterror(void);
~ClientSocket();
};


