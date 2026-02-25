#ifndef COMMAND_LINE_H
#define COMMAND_LINE_H

namespace Utils {

/**
 * @brief Utility class for processing command-line arguments.
 */
class CommandLine {
public:
    /**
     * @brief Parse command-line arguments and configure the application.
     */
    static void parse(int argc, char** argv);

    /**
     * @brief Print the application banner to the console.
     */
    static void printBanner();

    /**
     * @brief Print usage instructions.
     */
    static void printUsage();
};

} // namespace Utils

#endif // COMMAND_LINE_H
