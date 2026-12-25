#include <stdio.h>
#include <getopt.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "cli.h"

#ifndef VERSION
#define VERSION "0.0"
#endif

#ifndef TRIPLET
#define TRIPLET "unknown"
#endif

void print_help_text(char *progname);

tnt_cli_t tnt_cli(int argc, char **argv, int *err) {
  int c, option_index = 0;

  tnt_cli_t cli;

  /* default values */
  cli.seed = 0;
  cli.delim = '\n';
  cli.echo = NULL;
  cli.echo_count = 0;
  cli.ifile = NULL;
  cli.ofile = NULL;
  cli.flags = 0;
  cli.generator = "xoshiro256pp";
  cli.permutator = NULL;
  cli.perm_iter = 1;
  cli.n = UINT64_MAX;

  while( 1 ) {
    static struct option long_options[] = {
      { "input-file", required_argument, 0, 'i' },
      { "output-file", required_argument, 0, 'o' },
      { "seed", required_argument, 0, 's' },
      { "delimiter", required_argument, 0, 'd' },
      { "generator", required_argument, 0, 'g' },
      { "permutator", required_argument, 0, 'p' },
      { "head-count", required_argument, 0, 'n' },
      { "no-newline", no_argument, 0, 'l' },
      { "zero-terminated", no_argument, 0, 'z' },
      { "sort-first", no_argument, 0, 't' },
      { "echo", no_argument, 0, 'e' },
      { "help", no_argument, 0, 'h' },
      { "version", no_argument, 0, 'V' },
      { 0, 0, 0, 0 }
    };

    c = getopt_long(argc, argv, "hVi:o:s:d:g:p:n:lzte", long_options, &option_index);

    if(c == -1)
      break;

    switch(c) {
      case 'i':
        cli.ifile = optarg;
        break;
      case 'o':
        cli.ofile = optarg;
        break;
      case 's':
        cli.seed = strtoull(optarg, NULL, 10);
        cli.flags |= TNT_USERSEED;
        break;
      case 'd':
        cli.delim = *optarg; /* first character of string */
        break;
      case 'g':
        cli.generator = optarg;
        cli.permutator = NULL;
        break;
      case 'p':
        cli.permutator = optarg;
        cli.generator = NULL;

        const char *delim = strchr(optarg, ':');
        if (delim != NULL) {
          char *endptr;
          cli.perm_iter = strtoull(delim + 1, &endptr, 10);
          if (*endptr != '\0' || *(delim + 1) == '-' || cli.perm_iter == 0) {
            *err = TNT_ERR_INVALID_PERM;
            cli.perm_iter = 1;
          }
        }

        break;
      case 'n':
        cli.n = strtoull(optarg, NULL, 10);
        break;
      case 'l':
        cli.flags |= TNT_NONEWLINE;
        break;
      case 'z':
        cli.flags |= TNT_ZEROTERM;
        cli.delim = '\0';
        break;
      case 't':
        cli.flags |= TNT_SORTFIRST;
        break;
      case 'e':
        cli.flags |= TNT_ECHO;
        break;
      case 'h':
        print_help_text(*argv);
        exit(0);
      case 'V':
        printf("tntshuf %s\n%s\n", VERSION, TRIPLET);
        exit(0);
      case '?':
        print_help_text(*argv);
        exit(1);
      default:
        print_help_text(*argv);
        exit(1);
    }
  }

  /* handle remaining arguments for 'echo' flag */
  cli.echo_count = (size_t)(argc - optind);
  if (cli.echo_count > 0) {
    cli.echo = malloc(cli.echo_count * sizeof(tnt_token_t));
    if (cli.echo != NULL) {
      for (size_t i = 0; i < cli.echo_count; i++) {
        cli.echo[i].ptr = argv[optind + i];
        cli.echo[i].len = strlen(argv[optind + i]);
      }
    } else {
      *err = TNT_ERR_NOMEM;
    }
  }

  return(cli);
}

void print_help_text(char *progname) {
  printf( "Usage: %s [options]\n"
      "-i, --input-file ........ input file path, defaults to stdin\n"
      "-o, --output-file ....... output file path, overwrites without prompt, defaults to stdout\n"
      "-e, --echo .............. treat each argument as input line\n"
      "-s, --seed .............. seed for the PRNG\n"
      "-d, --delimiter ......... delimiter, defaults to newline\n"
      "-g, --generator ......... select PRNG, values: \"splitmix64\", \"xorshift64star\",\n"
      "                          \"xoroshiro1024pp\", default: \"xoshiro256pp\"\n"
      "-p, --permutator ........ select deterministic permutation algorithm\n"
      "                          syntax: <algorithm>[:iterations] (default: 1)\n"
      "                          algorithms: \"milk\", \"monge\", \"faro\"\n"
      "-n, --head-count ........ output only first N elements from shuffled list\n"
      "-l, --no-newline ........ omit new line at the end\n"
      "-z, --zero-terminated ... set delimiter to NULL ('\\0')\n"
      "-t, --sort-first ........ sort before shuffle\n"
      "-h, --help .............. show help and exit\n"
      "-V, --version ........... show version and exit\n",
      progname);
}

