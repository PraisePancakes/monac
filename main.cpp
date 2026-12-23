#include <fstream>
#include <iostream>
#include <memory>
#include <ostream>
#include <sstream>

#include "src/cfg/dev.hpp"
#include "src/cli/cli.hpp"
#include "src/comp_pipeline.hpp"
#include "src/globals/logger.hpp"
#include "src/monac/lex/lexer.hpp"
#include "src/monac/parse/parser.hpp"
#include "src/monac/prep/normalizer.hpp"
#include "src/monac/prep/prep.hpp"
#include "src/monac/printer/ast.hpp"
#include "src/monac/printer/formats.hpp"
#include "src/utils/directory_manager.hpp"
#define LIST   \
    X(1, 2, 3) \
    X(4, 5, 6)

using namespace cli;
template <typename ProcessCallback_>
bool mx_atomic_process(const std::vector<std::filesystem::path>& to_process, ProcessCallback_&& callback) {
    for (const auto& path : to_process) {
        utils::fs::directory_manager dm{path};
        auto files = dm.resolve_directory();
        if (!utils::fs::directory_manager::validate_extension(files, ".mm", ".mx")) {
            glob::log_info li{};
            glob::log(glob::log_info::LOG_TYPE::FATAL, std::format("Error validating monac file extension in path: {} => expected a .mm (module) / .mx(source) extension", path.c_str()), std::cerr);
            return EXIT_FAILURE;
        };
        for (const auto& f : files) {
            {
                std::ifstream ifs{f};
                if (ifs.is_open()) {
                    std::stringstream ss;
                    ss << ifs.rdbuf();
                    return callback(ss, f);
                } else {
                    glob::log(glob::log_info::LOG_TYPE::FATAL, std::format("Error opening file for I/O: {}", f.c_str()), std::cerr);
                    return EXIT_FAILURE;
                }
            }
        };
    }
    return EXIT_SUCCESS;
};

int main(int argc, char** argv) {
    if (argc < 2) {
        glob::log(glob::log_info::LOG_TYPE::FATAL, "No arguments passed to parse: try `monac --help` for more.", std::cerr);
        return EXIT_FAILURE;
    }
    std::stringstream args;
    for (int i = 1; i < argc; i++) {
        args << argv[i] << ' ';
    }

    try {
        cli::args cli{std::move(args)};
        cli.parse();
        auto cli_info = cli.result();

#if defined(DEV_PEDANTIC) && DEV_PEDANTIC
        std::cout << "inputs (source): " << std::endl;
        for (const auto& i : cli_info.all_paths) {
            std::cout << i << std::endl;
        }
#endif
        if (cli_info.flags.is_set(CLI_FLAGS::FLAG_HELP)) {
            glob::log(glob::log_info::LOG_TYPE::INFO, std::format("\n{}", cli.usage()), std::cout);
            throw cli_except("help exception");
        }

        if (cli_info.flags.is_set(CLI_FLAGS::FLAG_VERSION)) {
            glob::log(glob::log_info::LOG_TYPE::INFO, MONAC_VERSION, std::cout);
            throw cli_except("version exception");
        }
        if (cli_info.all_paths.empty()) {
            glob::log(glob::log_info::LOG_TYPE::FATAL, "no input files\ncompilation halted.", std::cout);
            throw cli_except("Cli couldn't parse any input files, see `monac --help` for more details.");
        }
        int MONAC__COMPILATION__PHASE__STATUS = mx_atomic_process(cli_info.all_paths, [&](std::stringstream& ss, const std::filesystem::path path) {
            monac::compilation_context ctx{path, ss.str()};
            monac::compilation_pipeline pipe(cli_info, std::move(ctx));
            pipe.init();
            return pipe.execute();
        });
        glob::log(glob::log_info::LOG_TYPE::INFO, std::format("Build finished with exit code: {}", MONAC__COMPILATION__PHASE__STATUS), std::clog);
        glob::report();
        return MONAC__COMPILATION__PHASE__STATUS;
    } catch (cli::cli_except& e) {
        glob::log(glob::log_info::LOG_TYPE::EXCEPT, e.what(), std::cerr);
        glob::report();
        return EXIT_FAILURE;
    } catch (monac::semantic::lex_error& e) {
        glob::log(glob::log_info::LOG_TYPE::EXCEPT, e.what(), std::cerr);
        glob::report();
        return EXIT_FAILURE;
    }
};