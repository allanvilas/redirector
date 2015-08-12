#include <boost/scoped_ptr.hpp>
#include <cstdlib>
#include <iostream>
#include <signal.h>
#include <stdexcept>
#include <string>

#include "config.hpp"

#ifdef HAVE_GETOPT_H
# include <getopt.h>
# include <unistd.h>
#endif

#include "config_manager.hpp"
#include "content_ruleset.hpp"
#include "file_access_logger.hpp"
#include "logger.hpp"
#include "processed_access.hpp"
#include "syslog_access_logger.hpp"
#include "user_limit.hpp"


static bool s_sig_hup = false;
static bool s_sig_usr1 = false;
static bool s_sig_int = false;

static void sighup_handler(int sig)
{
    s_sig_hup = true;
}

static void sigusr1_handler(int sig)
{
    s_sig_usr1 = true;
}

static void sigint_handler(int sig)
{
    s_sig_int = true;
}

static void show_usage(std::ostream &out)
{
    out << "\
Usage: redirector [args]\n\
\n\
Arguments:\n\
\n\
  -V          Display version information\n\
  -b <file>   Use <file> as the custom block pages file\n\
  -c <file>   Use <file> as the configuration file\n\
  -g <file>   Use <file> as the groups file\n\
  -h          Display this usage information message\n\
  -k          Only parse the rules file and exit\n\
  -l <file>   Use <file> as the log file\n\
  -q <file>   Use <file> as the time quota database\n\
  -r <file>   Use <file> as the rules file\n\
  -s <file>   Use <file> as the subnet lockdown file\n\
  -t <file>   Use <file> as the traffic quota database\n\
" << std::endl;
}

int main(int argc, char **argv)
{
    std::string config_file = DEFAULT_CONFIG_FILE;
    std::string rules_file = DEFAULT_RULES_FILE;
    std::string groups_file = DEFAULT_GROUPS_FILE;
    std::string subnet_lockdown_file = DEFAULT_SUBNET_LOCKDOWN_FILE;
    std::string custom_block_pages_file = DEFAULT_CUSTOM_BLOCK_PAGES_FILE;
    std::string traffic_quota_db_file = DEFAULT_TRAFFIC_QUOTA_DATABASE_FILE;
    std::string time_quota_db_file = DEFAULT_TIME_QUOTA_DATABASE_FILE;
    std::string log_file;
    bool parse_only = false;

    LOGGER_LOG_DEBUG("<debug> Startup");

    // Handle destructors on SIGINT and SIGTERM
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigint_handler;
    sigfillset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    LOGGER_LOG_DEBUG("<debug> Post sigint/sigterm handle");

    // Parse the command line arguments
    int c;
    while ((c = getopt(argc, argv, "Vb:c:g:hkl:q:r:s:t:")) != -1) {
        switch (c)
        {
            case 'V':
                std::cout << REDIRECTOR_VERSION_STRING << std::endl;
                return EXIT_SUCCESS;

            case 'b':
                custom_block_pages_file = optarg;
                break;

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

            case 'q':
                time_quota_db_file = optarg;
                break;

            case 'r':
                rules_file = optarg;
                break;

            case 's':
                subnet_lockdown_file = optarg;
                break;

            case 't':
                traffic_quota_db_file = optarg;
                break;

            default:
                show_usage(std::cerr);
                return EXIT_FAILURE;
        }
    }

    LOGGER_LOG_DEBUG("<debug> After command line load");

    // If we are in parse only mode, check if the rules file is valid
    if (parse_only) {
        try {
            g_config_manager.load(config_file);
            content_ruleset ruleset;
            ruleset.load(rules_file);
        }
        catch (std::exception &e) {
            std::cout << e.what() << std::endl;
            return EXIT_FAILURE;
        }
        std::cout << "Rules file syntax is correct." << std::endl;
        return EXIT_SUCCESS;
    }

    boost::scoped_ptr<content_ruleset> ruleset;
    bool first = true;
    std::string line;
    do {
        if (s_sig_int) {
            LOGGER_LOG_INFO("Received SIGINT or SIGTERM, exiting.");
            return EXIT_SUCCESS;
        }

        if (!first) {
            if (s_sig_hup)
                LOGGER_LOG_INFO("Received SIGHUP, reloading configuration");
            else if (s_sig_usr1)
                LOGGER_LOG_INFO("Received SIGUSR1, reloading quota databases");
        }

        LOGGER_LOG_DEBUG("<debug> Before config load");
        if (first || s_sig_hup) {
            // Parse the config file
            try {
                g_config_manager.load(config_file);
            }
            catch (std::exception &e) {
                LOGGER_LOG_ERR("FATAL: Error loading %s: %s", config_file.c_str(), e.what());
                return EXIT_FAILURE;
            }

            #ifdef ENABLE_USER_LIMIT
            // Load user limit configurations
            g_user_limit.load();
            #endif

            // Parse the rules file
            ruleset.reset(new content_ruleset);
            try {
                ruleset->load(rules_file);
            }
            catch (std::exception &e) {
                LOGGER_LOG_ERR("FATAL: Error loading %s: %s", rules_file.c_str(), e.what());
                return EXIT_FAILURE;
            }

            // Load the groups
            try {
                ruleset->load_groups(groups_file);
            }
            catch (std::exception &e) {
                LOGGER_LOG_ERR("FATAL: Error loading %s: %s", groups_file.c_str(), e.what());
                return EXIT_FAILURE;
            }

            // Load the subnet lockdown rules
            if (g_config_manager.is_using_subnet_lockdown()) {
                try {
                    ruleset->load_subnet_lockdown(subnet_lockdown_file);
                }
                catch (std::exception &e) {
                    LOGGER_LOG_ERR("FATAL: Error loading %s: %s", subnet_lockdown_file.c_str(), e.what());
                    return EXIT_FAILURE;
                }
            }

            // Load the custom block page rules
            if (g_config_manager.is_using_custom_block_pages()) {
                try {
                    ruleset->load_custom_block_pages(custom_block_pages_file);
                }
                catch (std::exception &e) {
                    LOGGER_LOG_ERR("FATAL: Error loading %s: %s", custom_block_pages_file.c_str(), e.what());
                    return EXIT_FAILURE;
                }
            }
        }

        LOGGER_LOG_DEBUG("<debug> Config manager set quotas");
        // Load the traffic quota database
        if (g_config_manager.is_using_traffic_quotas()) {
            try {
                ruleset->load_traffic_quotas(traffic_quota_db_file);
            }
            catch (std::exception &e) {
                LOGGER_LOG_ERR("FATAL: Error loading %s: %s", traffic_quota_db_file.c_str(), e.what());
                return EXIT_FAILURE;
            }
        }

        // Load the time quota database
        if (g_config_manager.is_using_time_quotas()) {
            try {
                ruleset->load_time_quotas(time_quota_db_file);
            }
            catch (std::exception &e) {
                LOGGER_LOG_ERR("FATAL: Error loading %s: %s", time_quota_db_file.c_str(), e.what());
                return EXIT_FAILURE;
            }
        }

        // Reset the SIGHUP flag or set up the signal handlers
        if (s_sig_hup) {
            s_sig_hup = false;
        }
        if (s_sig_usr1) {
            s_sig_usr1 = false;
        }
        if (first) {
            signal(SIGHUP, sighup_handler);
            signal(SIGUSR1, sigusr1_handler);
            first = false;
        }

        // Configure the access logger
        switch (g_config_manager.get_access_logger_type()) {
            case config_manager::AccessLoggerTypeFile: {
                file_access_logger *access_logger = new file_access_logger();
                if (log_file.empty())
                    access_logger->set_filename(g_config_manager.get_file_access_logger_path());
                else
                    access_logger->set_filename(log_file);
                g_access_logger = access_logger;
                break;
            }
            case config_manager::AccessLoggerTypeSyslog: {
                if (!log_file.empty())
                    LOGGER_LOG_WARN("Ignoring the -l argument as the syslog logger is being used.");

                syslog_access_logger *access_logger = new syslog_access_logger();
                access_logger->set_facility(g_config_manager.get_syslog_access_logger_facility());
                access_logger->set_priority(g_config_manager.get_syslog_access_logger_priority());
                g_access_logger = access_logger;
                break;
            }
        }

        LOGGER_LOG_DEBUG("<debug> Before first new line");
        // Process a line fetched from the standard input or one that we saved
        // the last time we fetched a line but had to reconfigure
        while (!line.empty() || std::getline(std::cin, line)) {
            if (s_sig_hup || s_sig_usr1)
                break;
            try {
                processed_access pa(line);
                ruleset->evaluate(pa);
                line.clear();
            }
            catch (std::exception &e) {
                LOGGER_LOG_WARN("Error handling request: %s", e.what());
                return EXIT_FAILURE;
            }
        }
    } while (s_sig_hup || s_sig_usr1);

    return EXIT_SUCCESS;
}
