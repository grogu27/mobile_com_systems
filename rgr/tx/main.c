#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#include "seq_gold.h"

#define IP_CL "255.255.255.255"
#define PORT_CL 7777
const char* message_stop = "_STOP_";

int main(){

    int fd_sock;
    struct sockaddr_in cl;
    ssize_t bytes_from_serv;

    char stdin_buf[255];

    char *res = fgets(stdin_buf, sizeof(stdin_buf), stdin);
    if (res == NULL) {
        perror("fgets");
        exit(EXIT_FAILURE);
    }
    printf("Name: %s\n", stdin_buf);

    if((fd_sock = socket(AF_INET, SOCK_DGRAM, 0)) < 0){
        perror("socket");
        exit(EXIT_FAILURE);
    }

    int flag = 1;
    if(setsockopt(fd_sock, SOL_SOCKET, SO_BROADCAST, &flag, sizeof(flag)) < 0){
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }
    // int check;
    // socklen_t len = sizeof(check);
    // if(getsockopt(fd_sock, SOL_SOCKET, SO_BROADCAST, &check, &len) < 0){
    //     perror("getsockopt");
    //     exit(EXIT_FAILURE);
    // }
    // printf("Broadcast is working?: %d\n", check);

    memset(&cl, 0, sizeof(cl));
    cl.sin_family = AF_INET;
    cl.sin_port = htons(PORT_CL);
    if(inet_pton(AF_INET, IP_CL, &cl.sin_addr) != 1){
        perror("inet_pton");
        exit(EXIT_FAILURE);
    }
    
    uint8_t *seq = NULL;
    seq = seq_gold(seq);
    uint8_t *message = malloc(sizeof(uint8_t) * (PERIOD_GOLD + strlen(stdin_buf)));
    memcpy(message, seq, PERIOD_GOLD);
    memcpy(message + PERIOD_GOLD, stdin_buf, strlen(stdin_buf));
    if (seq == NULL){
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    printf("Server running...\n");
    
    bytes_from_serv = sendto(fd_sock, message, 31, 0, (struct sockaddr*)&cl, sizeof(cl));
    if(bytes_from_serv < 0){
        perror("sendto");
        exit(EXIT_FAILURE);
    }
    printf("Server send broadcast message: ");
    for (int i = 0; i < PERIOD_GOLD; i++) {
        printf("%d", seq[i]);
    }
    printf("\nSend bytes: %zd\n", bytes_from_serv);    
    sendto(fd_sock, message_stop, strlen(message_stop)+1, 0, (struct sockaddr*)&cl, sizeof(cl));
    if(bytes_from_serv < 0){
        perror("sendto");
        exit(EXIT_FAILURE);
    }

    free(seq);
    close(fd_sock);
    return 0;
}