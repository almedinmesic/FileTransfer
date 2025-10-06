#include <arpa/inet.h>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <iostream>
#include <cstring>

const size_t BUFF_SIZE = 4096;
const size_t FILENAME = 256;

void fail(const char* str)
{
  perror(str);
  exit(1);
}

void sendFile(int sock_fd, const char* filename)
{
  FILE* fp = fopen(filename, "rb");
  if(!fp)
  {
    fail("Failed to open a file");
  }

  const char* base = strrchr(filename, '/');
  const char* name = base ? base + 1 : filename;
  write(sock_fd, name, strlen(name) + 1);

  char buffer[BUFF_SIZE];
  size_t n;
  while((n = fread(buffer, 1, sizeof(buffer), fp)) > 0)
  {
    if(write(sock_fd, buffer, n) < 0)
    {
      fail("Failed to write");
    }
  }

  fclose(fp);
  std::cout<<"File sent successfully"<<std::endl;
}

void reciveFile(int sock_fd)
{
  char filename[FILENAME];
  size_t i = 0;
  char c;
  while(read(sock_fd, &c,1) == 1 && c != '\0' && i < sizeof(filename)-1)
    filename[i++] = c;
  filename[i] = '\0';
  /*if(read(sock_fd, filename, sizeof(filename)) <= 0)
  {
    fail("Failed to read filename");
  }*/

  FILE* fp = fopen(filename, "wb");
  if(!fp)
  {
    fail("Failed to open for writing");
  }

  char buffer[BUFF_SIZE];
  ssize_t n;
  while((n = read(sock_fd, buffer, sizeof(buffer))) > 0)
  {
    fwrite(buffer, 1, n, fp);
  }
  fclose(fp);
  std::cout<<"File received successfully: "<<filename<<std::endl;   
}

int main(int argc, char* argv[])
{
  std::string mode = argv[1];
  if(argc < 3)
  {
    std::cerr<<"Usage:\n";
    std::cerr<<"Receive: "<<argv[0]<<" receive tcp <port>\n";
    std::cerr<<"Send: "<<argv[0]<<" send tcp <host> <port> <file>\n";
    return 1;
  }

  if(mode == "receive")
    {
      int port = std::stoi(argv[3]);
      int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
      if(sock_fd < 0)
      {
        fail("Failed to create the socket");
      }
      int opt = 1;
      setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
      sockaddr_in my_address;
      bzero(&my_address, sizeof(my_address));
      my_address.sin_family = AF_INET;
      my_address.sin_port = htons(port);
      my_address.sin_addr.s_addr = htonl(INADDR_ANY);
      if(bind(sock_fd, reinterpret_cast<sockaddr*>(&my_address), sizeof(my_address)) < 0)
      {
        fail("Failed to bind the socket");
      }
      if(listen(sock_fd, 5) < 0)
      {
        fail("Listen failed");
      }
      int client_fd = accept(sock_fd, nullptr, nullptr);
      if(client_fd < 0)
      {
        fail("Accept failed");
      }
      reciveFile(client_fd);
      close(client_fd);
      close(sock_fd);
    }
  else if(mode == "send")
    {
      if(argc < 6)
      {
        std::cerr<<"Usage: "<<argv[0]<<" send tcp <host> <port> <file>\n";
        return 1;
      }

      const char* host = argv[3];
      int port = std::stoi(argv[4]);
      const char* filename = argv[5];

      int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
      if(sock_fd < 0)
      {
        fail("Fail to create the socket");
      }
      sockaddr_in addr;
      bzero(&addr, sizeof(addr));
      addr.sin_family = AF_INET;
      addr.sin_port= htons(port);
      if(inet_pton(AF_INET, host, &addr.sin_addr)<=0)
      {
        fail("Failed to bind the socket");
      }
      if(connect(sock_fd, (sockaddr*)&addr, sizeof(addr))<0)
      {
        fail("Failed to connect the socket");
      }
      sendFile(sock_fd, filename);
      close(sock_fd);
    }
  else
  {
      std::cerr<<"Unknown mode: "<<mode<<"\n";
      return 1;
  }
 
}
