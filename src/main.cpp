#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

#include "config.hpp"

#ifdef HAVE_GETOPT_H
# include <getopt.h>
#endif

#include "access_logger.hpp"
#include "config_manager.hpp"
#include "content_ruleset.hpp"
#include "logger.hpp"
#include "processed_access.hpp"

static void show_usage(std::ostream &out)
{
    out << "\
Usage: netfilter [args]\n\
\n\
Arguments:\n\
\n\
  -V          Display version information\n\
  -c <file>   Use <file> as the configuration file\n\
  -g <file>   Use <file> as the groups file\n\
  -h          Display this usage information message\n\
  -k          Parse the rules file\n\
  -l <file>   Use <file> as the log file\n\
  -r <file>   Use <file> as the rules file\n" << std::endl;
}

int main(int argc, char **argv)
{
    std::string config_file = DEFAULT_CONFIG_FILE;
    std::string rules_file = DEFAULT_RULES_FILE;
    std::string groups_file = DEFAULT_GROUPS_FILE;
    std::string log_file = DEFAULT_LOG_FILE;
    bool parse_only = false;

    // Parse the command line arguments
    int c;
    while ((c = getopt(argc, argv, "Vc:g:hkl:r:")) != -1) {
        switch (c)
        {
            case 'V':
                std::cout << REDIRECTOR_VERSION_STRING << std::endl;
                return EXIT_SUCCESS;

            case 'c':
                config_file = optarg;
                break;

            case 'g':
                groups_file = optarg;
                break;

            case 'h':
                show_usage(std::cout);
                return EXIT_SUCCESS;

            case 'k':
                parse_only = true;
                break;

            case 'l':
                log_file = optarg;
                break;

            case 'r':
                rules_file = optarg;
                break;

            default:
                show_usage(std::cerr);
                return EXIT_FAILURE;
        }
    }

    // Parse the config file
    if (!parse_only) {
        try {
            g_config_manager.load(config_file);
        }
        catch (std::exception &e) {
            LOG_ERR("FATAL: Error loading %s: %s",
                    config_file.c_str(), e.what());
            return EXIT_FAILURE;
        }
    }

    // Parse the rules file
    content_ruleset ruleset;
    try {
        ruleset.load(rules_file);
    }
    catch (std::exception &e) {
        if (parse_only)
            std::cout << e.what() << std::endl;
        else
            LOG_ERR("FATAL: Error loading %s", rules_file.c_str(), e.what());
        return EXIT_FAILURE;
    }
    if (parse_only) {
        std::cout << "Rules file syntax is correct." << std::endl;
        return EXIT_SUCCESS;
    }

    // Load the groups
    try {
        ruleset.load_groups(groups_file);
    }
    catch (std::exception &e) {
        LOG_ERR("FATAL: Error loading %s: %s", groups_file.c_str(), e.what());
        return EXIT_FAILURE;
    }

    // Evaluate the requests from standard input
    g_access_logger.set_filename(log_file);
    std::string line;
    while (std::getline(std::cin, line)) {
        try {
            processed_access pa(line);
            ruleset.evaluate(pa);
        }
        catch (std::exception &e) {
            LOG_WARN("Error handling request: %s", e.what());
        }
    }

    return EXIT_SUCCESS;
}
