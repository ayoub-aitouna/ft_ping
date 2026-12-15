#include "../include/arg_parser.h"

int	parse_args(int ac, char **av, ping_config_t *args)
{
	struct option *long_options;
	char *short_options;
	int opt;

    if (!args)
        return 1;

    args->ttl = 64;
    args->flags = 0x0;
    args->interval = 1;
    args->count = -1;
    args->preload = 0;
    args->timeout = 0;

    short_options = "Vh"
                    "l:i:c:w:W:t:P:s:p:"
                    "vfnT"
                    "?";
    long_options = (struct option[]){
        {"ttl", required_argument, NULL, 't'},
        {"ip-timestamp", required_argument, NULL, 'P'},
        {"help", no_argument, NULL, 'h'},
        {"usage", no_argument, NULL, 'u'},
        {"version", no_argument, NULL, 'V'},
        {NULL, 0, NULL, 0}};

    while ((opt = getopt_long(ac, av, short_options, long_options, NULL)) != -1)
    {
        switch (opt)
        {
        case 'f':
            args->flags |= PING_FLOOD;
            args->interval = 0.01;
            break;
        case 'l':
            args->flags |= PING_PRELOAD;
            args->preload = validate_int_value(optarg);
            if (args->preload > 3)
                handle_exit("cannot set preload to value greater than 3", 1);
            break;
        case 'n':
            args->flags |= PING_NO_REVERSE_DNS;
            break;
        case 't':
            args->ttl = validate_int_value(optarg);
            break;
        case 'c':
            args->count = validate_int_value(optarg);
            break;
        case 'i':
            args->interval = atof(optarg);
            break;
        case 'v':
            args->flags |= PING_VEBROSE;
            break;
        case 'w':
            args->timeout = validate_int_value(optarg);
            break;
        case 'V':
            print_version();
            exit(0);
        case '?':
            if (optind > 1 && strcmp(av[optind - 1], "-?") == 0)
            {
                print_helper();
                exit(0);
            }
            printf("Try '%s --help' or 'ping --usage' for more information.\n", TARGET_NAME);
            exit(64);
            break;
        case 'u':
            print_usage();
            exit(0);
        case 'h':
            print_helper();
            exit(0);
        }
    }
    if (ac - optind != 1)
    {
        printf("%s: missing host operand\n", TARGET_NAME);
        printf("Try '%s --help' or 'ping --usage' for more information.\n", TARGET_NAME);
        exit(64);
    }
    args->packet_size = 56;
    args->hostname = av[optind];
    args->ip_type = get_address_type(args->hostname);
    args->dest_addr = dns_lookup(args->hostname);
    if (args->ip_type != ADRESS_IP4)
        inet_ntop(AF_INET, &(args->dest_addr.sin_addr), args->ip, INET_ADDRSTRLEN);
    else
        snprintf(args->ip, sizeof(args->ip), "%s", av[optind]);
    return 0;
}

void print_version()
{
    printf("%s version 1.0.0\n", TARGET_NAME);
}

int validate_int_value(char *str)
{
    int len, i, value;
    char wb[1025];

    len = strlen(str);
    i = 0;

    if (str[i] == '-' || str[i] == '+')
        i++;
    for (; i < len; i++)
    {
        if (!isdigit(str[i]))
        {
            sprintf(wb, "%s: invalid argument: %s", TARGET_NAME, str);
            handle_exit(wb, 1);
        }
    }
    value = atoi(str);
    if (value < 0 || value > 65536)
    {
        sprintf(wb, "%s: invalid argument: '%s': out of range: 1 <= value <= 65536", TARGET_NAME, str);
        handle_exit(wb, 1);
    }

    return value;
}

void print_usage(void)
{
    printf("Usage: %s [-VhvfnTu?] [-l NUMBER] [-i NUMBER] [-c NUMBER] [-w N]\n"
           "            [-W N] [-t N] [-P FLAG] [-s NUMBER] [-p PATTERN]\n"
           "            [--ttl=N] [--ip-timestamp=FLAG] [--help] [--usage]\n"
           "            [--version] HOST ...\n",
           TARGET_NAME);
}
void print_helper(void)
{
    printf(
        "Usage: %s [OPTION...] HOST ...\n"
        "Send ICMP ECHO_REQUEST packets to network hosts.\n"
        "\n"
        "Options valid for all request types:\n"
        "\n"
        "  -c, --count=NUMBER         stop after sending NUMBER packets\n"
        "  -i, --interval=NUMBER      wait NUMBER seconds between sending each packet\n"
        "  -n, --numeric              do not resolve host addresses\n"
        "     --ttl=N                specify N as time-to-live\n"
        "  -v, --verbose              verbose output\n"
        "  -w, --timeout=N            stop after N seconds\n"
        "\n"
        "Options valid for --echo requests:\n"
        "\n"
        "  -f, --flood                flood ping (root only)\n"
        "     --ip-timestamp=FLAG    IP timestamp of type FLAG, which is one of\n"
        "                            \"tsonly\" and \"tsaddr\"\n"
        "  -l, --preload=NUMBER       send NUMBER packets as fast as possible before\n"
        "                            falling into normal mode of behavior (root only)\n"
        "  -p, --pattern=PATTERN      fill ICMP packet with given pattern (hex)\n"
        "\n"
        "  -?, --help                 give this help list\n"
        "     --usage                give a short usage message\n"
        "  -V, --version              print program version\n"
        "\n"
        "Mandatory or optional arguments to long options are also mandatory or optional\n"
        "for any corresponding short options.\n"
        "\n",
        TARGET_NAME);
}

short get_address_type(char *hostname)
{
    struct in_addr dst;
    // inet_pton returns 1 if the address was successfully parsed
    if (inet_pton(AF_INET, hostname, &dst) == 1)
    {
        return ADRESS_IP4;
    }
    return ADRESS_HOSTNAME;
}