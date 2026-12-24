
#include "../include/network_io.h"

int send_icmp_packet(int sock, struct sockaddr_in dest_addr, icmp_packet_t icmp_packet)
{
    if (sendto(sock, &icmp_packet, sizeof(icmp_packet), 0,
               (struct sockaddr *)&dest_addr, sizeof(dest_addr)) < 0)
    {
        perror("sendto has Failed");
        exit(1);
    }
    print_icmp_packet(&icmp_packet, "sent_icmp_packet");
    return sizeof(icmp_packet);
}

void print_ip_address(uint32_t saddr)
{
    struct in_addr ip_addr;
    ip_addr.s_addr = saddr;
    printf("Source IP Address: %s\n", inet_ntoa(ip_addr));
}

icmp_packet_t *recieve_icmp_packet(int sock, struct sockaddr_in *from, socklen_t from_len)
{
    struct iphdr *ip_hdr;
    icmp_packet_t *icmp_packet;
    char buffer[1024];

    icmp_packet = malloc(sizeof(icmp_packet_t));
    if (recvfrom(sock, buffer, sizeof(buffer), 0, (struct sockaddr *)from, &from_len) < 0)
    {
        perror("recvfrom has Failed");
        return NULL;
    }

    ip_hdr = (struct iphdr *)buffer;
    memcpy(icmp_packet, buffer + ip_hdr->ihl * 4, sizeof(icmp_packet_t));
    print_icmp_packet(icmp_packet, "recieved_icmp_packet");
    return icmp_packet;
}



enum SENT_STATUS proccess_send(ping_config_t *args, ping_stats_t *statics, struct timeval *timeout, int sockfd, int seq)
{
    int bytes;

    if (args->count != 0 && statics->sent >= args->count)
        return -3;
    if ((args->timeout != 0 && time_cmp(timeout)))
        return -2;
    if ((bytes = send_icmp_packet(sockfd, args->dest_addr, build_icmp_packet(seq))) < 0)
        return -1;
    if (args->flags & PING_FLOOD)
    {
        fputs(FLOOD_INDECATOR, stdout);
        fflush(stdout);
    }
    statics->sent += 1;
    return 0;
}
