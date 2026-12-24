#include "../include/ft_ping.h"
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/time.h>

int running = true;

int main(int ac, char **av)
{
	ping_config_t args;
	int sock, epoll_fd;

	signal(SIGINT, inthandler);
	setvbuf(stdout, NULL, _IONBF, 0);
	parse_args(ac, av, &args);
	sock = setup_socket(args.ttl);
	epoll_fd = setup_epoll(sock);
	ping_start_msg(args);
	proccess_events(epoll_fd, sock, args);
	close(epoll_fd);
	close(sock);
	return EXIT_SUCCESS;
}

int setup_socket(int ttl)
{
	struct protoent *protocol;
	int sock;

	protocol = getprotobyname("icmp");
	if ((sock = socket(AF_INET, SOCK_RAW, protocol->p_proto)) < 0)
		handle_exit("Failed while trying to open a raw socket", 0);

	if (setsockopt(sock, IPPROTO_IP, IP_TTL, &ttl, sizeof(ttl)) < 0)
		handle_exit("Failed while trying to Set TTL using setsockopt", 0);

	return sock;
}

int setup_epoll(int sock)
{
	struct epoll_event ev;
	int epoll_fd;

	if ((epoll_fd = epoll_create1(0)) < 0)
	{
		close(epoll_fd);
		handle_exit("epoll create failed. ", 0);
	}

	ev.events = EPOLLIN | EPOLLOUT;
	ev.data.fd = sock;

	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sock, &ev) < 0)
	{
		close(epoll_fd);
		handle_exit("epoll ctl failed .", 0);
	}

	return epoll_fd;
}

void inthandler()
{
	running = false;
}

void proccess_events(int epoll_fd, int sockfd, ping_config_t args)
{
	struct epoll_event events[1];
	char sender_ip_str[INET_ADDRSTRLEN];
	struct timeval next, now, timeout, gracfull;
	icmp_packet_t *packet;
	__uint32_t seq;
	struct timespec start, record[MAX_SEQ_REC];
	ping_stats_t statics;
	int fds, epoll_timeout;
	double rtt;
	enum SENT_STATUS send_status;
	struct sockaddr_in client_addr;
	char hostname[NI_MAXHOST];
	socklen_t addr_len = sizeof(client_addr);

	clock_gettime(CLOCK_MONOTONIC, &start);
	seq = 0;
	statics.min = 1e9;
	statics.max = 0;
	statics.sent = 0;
	statics.recieved = 0;
	statics.sum_rrt = 0;
	gracfull.tv_sec = 0;
	gracfull.tv_usec = 0;

	next.tv_sec = 0;
	next.tv_usec = 0;
	timeout = get_timeout(args.timeout);
	epoll_timeout = (args.flags & PING_FLOOD) ? 0 : 10;

	while (running)
	{
		gettimeofday(&now, 0);
		if (next.tv_sec == 0)
		{
			next = now;
			update_next_date(&next, args.interval);
		}
		if ((fds = epoll_wait(epoll_fd, events, 1, epoll_timeout)) < 0)
		{
			if (errno == EINTR)
				continue; // Safeguard Ctrl+C interrupts
			handle_exit("epoll wait failed .", 0);
		}

		if (fds == 0)
		{
			printf("Timout wailting for packet. \n");
			continue;
		}
		if ((events->events & EPOLLIN))
		{
			if (!(packet = recieve_icmp_packet(sockfd, &client_addr, addr_len)))
				continue;
			inet_ntop(AF_INET, &(client_addr.sin_addr), sender_ip_str, INET_ADDRSTRLEN);
			seq = packet->icmp_hdr.un.echo.sequence;
			if (packet->icmp_hdr.type != ICMP_ECHOREPLY || packet->icmp_hdr.code != 0)
			{
				if (packet->icmp_hdr.type == ICMP_TIME_EXCEEDED && packet->icmp_hdr.code == 0)
				{
					printf("%d bytes from ", args.packet_size + 36);
					if (!(args.flags & PING_NO_REVERSE_DNS) &&
						getnameinfo((struct sockaddr *)&client_addr, addr_len, hostname,
									NI_MAXHOST, NULL, 0, NI_NAMEREQD) == 0)
						printf("%s (%s): Time to live exceeded\n", hostname, sender_ip_str);
					else
						printf("%s: Time to live exceeded\n", sender_ip_str);
				}
				free(packet);
				continue;
			}
			rtt = get_round_time(record[seq % MAX_SEQ_REC]);
			ping_report(rtt, seq, sender_ip_str, args);
			update_ping_stats(&statics, rtt);
			free(packet);
		}
		if (gracfull.tv_sec != 0 && (time_cmp(&gracfull) || statics.sent == statics.recieved))
			break;

		if (time_cmp(&next))
		{
			do
			{
				clock_gettime(CLOCK_MONOTONIC, &record[statics.sent % MAX_SEQ_REC]);
				send_status = proccess_send(&args, &statics, &timeout, sockfd, statics.sent);
			} while (args.flags & PING_PRELOAD && statics.sent < (uint32_t)args.preload);
			if (send_status == COUNT_LIMIT)
			{
				if (gracfull.tv_sec == 0)
					gracfull = get_timeout(1);
				continue;
			}
			if (send_status == TIMEOUT)
				break;
			args.flags &= ~PING_PRELOAD;
			update_next_date(&next, args.interval);
		}
	}

	statics.total_rrt = get_round_time(start);

	static_report(args, statics);
}
