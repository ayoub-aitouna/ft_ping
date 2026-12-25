#include "../include/ping_report.h"

void ping_report(double rtt, int seq, char *sender_ip, ping_config_t args)
{

    if (args.flags & PING_FLOOD)
    {
        fputs(CLEAR_CHAR, stdout);
        fflush(stdout);
        return;
    }
    printf("%d bytes from ", args.packet_size + 8);
    printf("%s: icmp_seq=%d ttl=%d time=%.3f ms\n", sender_ip, seq, args.ttl, rtt);
}

void ping_start_msg(ping_config_t args)
{
    printf("PING %s (%s): %d data bytes", args.hostname, args.ip, args.packet_size);
    if (args.flags & PING_VEBROSE)
        printf(", id 0x%x = %d", getpid(), getpid());
    printf("\n");
}

void print_icmp_packet(icmp_packet_t *packet, char *title)
{
    if (!LOG)
        return;
    printf("┌------------------------------%s------------------------┐\n", title);
    printf("| ICMP Header:\n");
    printf("| Type: %d, Code: %d, ID: %d, Sequence: %d, Checksum: 0x%x\n",
           packet->icmp_hdr.type, packet->icmp_hdr.code, packet->icmp_hdr.un.echo.id,
           packet->icmp_hdr.un.echo.sequence, packet->icmp_hdr.checksum);

    printf("|---------------------------------------------------------------------|\n");
    printf("| ICMP Payload: time:%lds:%ldns \n%s\n", packet->payload.timestamp.tv_sec, packet->payload.timestamp.tv_nsec, packet->payload.msg);
    printf("└---------------------------------------------------------------------┘\n");
}

void calculate_ping_stats(ping_stats_t *ping_stats)
{
    ping_stats->mdev = 0.0; // calculate it later
    int lost_count = ping_stats->sent - ping_stats->recieved;
    ping_stats->lost = ((float)lost_count / ping_stats->sent) * 100;
    ping_stats->avg = ping_stats->sum_rrt / ping_stats->recieved;

    // 3. Inline Standard Deviation (mdev) calculation
    double N = (double)ping_stats->recieved;
    double variance = (ping_stats->sum_squares_rrt - ((ping_stats->sum_rrt * ping_stats->sum_rrt) / N)) / N;

    // Handle minor floating-point precision inaccuracies around zero
    if (variance < 0)
        variance = 0;

    ping_stats->mdev = ft_sqrt(variance);
}

void update_ping_stats(ping_stats_t *statics, double rtt)
{
    if (rtt > statics->max)
        statics->max = rtt;
    if (rtt < statics->min)
        statics->min = rtt;
    statics->recieved += 1;
    statics->sum_rrt += rtt;
    statics->sum_squares_rrt += (rtt * rtt);
}

void static_report(ping_config_t args, ping_stats_t statics)
{
    calculate_ping_stats(&statics);
    printf("--- %s ping statistics ---\n", args.hostname);
    printf("%d packets transmitted, %d packets received, %.0f%% packet loss\n",
           statics.sent, statics.recieved, statics.lost);
    if (statics.recieved)
        printf("round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n",
               statics.min, statics.avg, statics.max, statics.mdev);
}
