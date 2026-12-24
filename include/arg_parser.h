#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <limits.h>
#include <errno.h>
#include <getopt.h>
#include <bits/getopt_core.h>
#include "./types.h"
#include "./utils.h"

void print_helper();
void print_usage(void);
short get_address_type(char *hostname);
int parse_args(int ac, char **av, ping_config_t *args);
void print_version();
bool validate_ulong_range(const char *str, unsigned long min, unsigned long max, unsigned long *val);