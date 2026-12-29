#ifndef COMP_PIPELINE_HPP
#define COMP_PIPELINE_HPP
#include <queue>
#include <vector>

#include "cli/cli.hpp"
#include "cli/flags.hpp"
#include "monac/lex/lexer.hpp"
#include "monac/parse/parser.hpp"
#include "monac/prep/normalizer.hpp"
#include "monac/prep/prep.hpp"
#include "monac/printer/ast.hpp"
#include "monac/printer/formats.hpp"
#include "monac/symres/env.hpp"
#include "monac/symres/resolver.hpp"
namespace monac {
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//                                                                                                                                        ||
//    ▄██▀▄▀█▄  ▄██▀█▄  ▄██▀█▄  ▄██▀█▄  ███▀██       ███▀██  ▄██▀█▄  ▄██▀▄▀█▄  ███▀█▄  ███  ███     ▄██▀█▄ █▀███▀██  ███  ▄██▀█▄  ▄██▀█▄  ||
//    ███ █ ██ ▀███ ██ ▀███ ██  ███ ██ ▄███         ▄███    ▀███ ██  ███ █ ██ ▀███▀▀▀  ███ ▀███     ███ ██   ███     ███ ▀███ ██ ▀███ ██  ||
//   ▀███   ██  ███ ██  ███ ██ ▀███▀██  ███ ▄▄       ███ ▄▄  ███ ██ ▀███   ██  ███    ▀███  ███ ▄▄ ▀███▀██   ███    ▀███  ███ ██  ███ ██  ||
//    ▀▀▀    ▀  ▀▀▀▀▀   ▀▀▀ ▀▀  ▀▀▀ ▀▀   ▀▀▀▀▀        ▀▀▀▀▀  ▀▀▀▀▀   ▀▀▀    ▀  ▀▀▀     ▀▀▀   ▀▀▀▀▀  ▀▀▀ ▀▀   ▀▀▀     ▀▀▀  ▀▀▀▀▀   ▀▀▀ ▀▀  ||                                                     //
//========================================================================================================================================||
//   0) preprocess (go through every file .mm/.mx and expand macro defs)                                                                  ||
//   1) mds (module dependancy scheduler)                                                                                                 ||
//      * go through all modules                                                                                                          ||
//      * set up the DAG, sort them topologically                                                                                         ||
//   2) bmi (built module interface) keep in outer scope so once we build source files we can retrieve symbols from here                  ||
//      * recieve the sorted DAG                                                                                                          ||
//      * go through each module and build them (set up symbol table {exports, imports, sealed, etc..})                                   ||
//   3) lex                                                                                                                               ||
//   4) parse                                                                                                                             ||
//   5) static analysis                                                                                                                   ||
//   6) whatever the f*ck else                                                                                                            ||
//   7) generate asm                                                                                                                      ||
//   9) optimization passes                                                                                                               ||
//   8) link                                                                                                                              ||
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct compilation_context final {
    compilation_context(std::filesystem::path sp, const std::string& s) : _m_source_path{sp}, _m_source{s} {};
    compilation_context(const compilation_context&) = delete;
    compilation_context& operator=(const compilation_context&) = delete;
    compilation_context(compilation_context&&) = default;
    compilation_context& operator=(compilation_context&&) = default;
    ~compilation_context() = default;

    [[nodiscard]] std::string normalized() const noexcept { return _m_normalized; };
    [[nodiscard]] monac::prep::prep_info preprocessed() const noexcept { return _m_preprocessed; };
    [[nodiscard]] std::vector<monac::semantic::token> tokens() const noexcept { return _m_tokens; };
    [[nodiscard]] std::vector<monac::semantic::stmt_t> ast() const noexcept { return _m_ast; };
    [[nodiscard]] std::filesystem::path source_path() const noexcept { return _m_source_path; };
    [[nodiscard]] std::string source() const noexcept { return _m_source; };
    [[nodiscard]] memory::arena_list& arenas() { return _m_arenas; };
    [[nodiscard]] monac::semantic::environment<std::string, monac::semantic::stmt_t>& env() { return _m_env; };

    void set_preprocessed(const monac::prep::prep_info& p) { this->_m_preprocessed = p; };
    void set_normalized(const std::string& s) { this->_m_normalized = s; };
    void set_tokens(const std::vector<monac::semantic::token>& toks) { this->_m_tokens = toks; }
    void set_ast(const std::vector<monac::semantic::stmt_t>& ast) { this->_m_ast = ast; }
    void set_env(monac::semantic::environment<std::string, monac::semantic::stmt_t>&& env) { this->_m_env = std::move(env); };

   private:
    monac::semantic::environment<std::string, monac::semantic::stmt_t> _m_env;
    memory::arena_list _m_arenas;
    std::filesystem::path _m_source_path;
    std::string _m_source;
    std::string _m_normalized;
    monac::prep::prep_info _m_preprocessed;
    std::vector<monac::semantic::token> _m_tokens;
    std::vector<monac::semantic::stmt_t> _m_ast;
};

class stage {
   protected:
    compilation_context& ctx;

   public:
    stage(compilation_context& ctx) : ctx{ctx} {};
    virtual void execute() = 0;
    virtual std::string info() const noexcept = 0;
    virtual ~stage() = default;
};

class normalizer_stage final : public stage {
   public:
    normalizer_stage(compilation_context& ctx) : stage(ctx) {};
    void execute() override {
        std::stringstream ss{this->ctx.source()};
        ctx.set_normalized(monac::prep::normalizer{ss}.process());
    }
    [[nodiscard]] std::string info() const noexcept override {
        return std::format("Normalized {} with contents:\n{}\n\n", this->ctx.source_path().c_str(), ctx.normalized());
    };
};

class preprocessor_stage final : public stage {
   public:
    preprocessor_stage(compilation_context& ctx) : stage(ctx) {};
    void execute() override {
        monac::prep::preprocessor prep{this->ctx.normalized()};
        ctx.set_preprocessed(prep.process());
    }

    [[nodiscard]] std::string info() const noexcept override {
        return std::format("Preprocess {} with contents:\n{}\n\n", this->ctx.source_path().c_str(), ctx.preprocessed());
    };
};

class lexer_stage final : public stage {
   public:
    lexer_stage(compilation_context& ctx) : stage(ctx) {};
    void execute() override {
        monac::semantic::lexer lexer{ctx.preprocessed().expanded};
        ctx.set_tokens(lexer.process());
    }

    [[nodiscard]] std::string info() const noexcept override {
        return std::format("Lexer {} with contents:\n{}\n", this->ctx.source_path().c_str(), ctx.tokens());
    };
};
struct parse_error_package : public std::exception {
    std::vector<std::string> _m_errors;
    parse_error_package(const std::vector<std::string>& s) : _m_errors{s} {};
    [[nodiscard]] const char* what() const noexcept {
        return "PARSING STAGE ERROR";
    };
};
class parser_stage final : public stage {
   public:
    parser_stage(compilation_context& ctx) : stage(ctx) {};
    void execute() override {
        monac::semantic::parser parser{this->ctx.tokens(), this->ctx.arenas()};
        auto parsed = parser.process();
        if (!parsed) throw parse_error_package(parsed.error());
        ctx.set_ast(parsed.value());
    }

    [[nodiscard]] std::string info() const noexcept override {
        printer::ast_printer printer{ctx.ast()};
        return std::format("Parsed AST {} with contents:\n{}\n", this->ctx.source_path().c_str(), printer.as_string());
    };
};
struct symres_error_package : public std::exception {
    std::vector<std::string> _m_errors;
    symres_error_package(const std::vector<std::string>& s) : _m_errors{s} {};
    [[nodiscard]] const char* what() const noexcept {
        return "SYMBOL RESOULTION STAGE ERROR";
    };
};
class symbol_resolution_stage final : public stage {
   public:
    symbol_resolution_stage(compilation_context& ctx) : stage{ctx} {};
    void execute() override {
        monac::semantic::symbol_resolver resolver{this->ctx.ast()};
        auto res = resolver.process();
        if (!res) throw symres_error_package(res.error());
        ctx.set_env(std::move(res.value()));
    };
    [[nodiscard]] std::string info() const noexcept override {
        return std::format("Resolved Symbols\n");
    };
};
class compilation_pipeline final {
    cli::cli_info _m_cli_info;
    std::queue<std::unique_ptr<stage>> _m_process_q;
    compilation_context _m_ctx;
    void add_stage(std::unique_ptr<stage> s) {
        this->_m_process_q.push(std::move(s));
    };
    [[nodiscard]] bool needs_preprocessed() const noexcept {
        return _m_cli_info.flags.is_set_or(cli::CLI_FLAGS::FLAG_PREP, cli::CLI_FLAGS::FLAG_LEX, cli::CLI_FLAGS::FLAG_AST, cli::CLI_FLAGS::FLAG_SYM);
    };
    [[nodiscard]] bool needs_lexing() const noexcept {
        return _m_cli_info.flags.is_set_or(cli::CLI_FLAGS::FLAG_LEX, cli::CLI_FLAGS::FLAG_AST, cli::CLI_FLAGS::FLAG_SYM);
    }
    [[nodiscard]] bool needs_parsing() const noexcept {
        return _m_cli_info.flags.is_set_or(cli::CLI_FLAGS::FLAG_AST, cli::CLI_FLAGS::FLAG_SYM);
    };
    [[nodiscard]] bool pipeline_short_circuit() const noexcept {
        return _m_cli_info.flags.is_set_or(cli::CLI_FLAGS::FLAG_PREP, cli::CLI_FLAGS::FLAG_LEX, cli::CLI_FLAGS::FLAG_AST, cli::CLI_FLAGS::FLAG_NORM, cli::CLI_FLAGS::FLAG_SYM);
    }

   public:
    compilation_pipeline() = delete;
    compilation_pipeline(const compilation_pipeline&) = delete;
    compilation_pipeline(compilation_pipeline&&) = default;
    compilation_pipeline& operator=(const compilation_pipeline&) = delete;
    compilation_pipeline& operator=(compilation_pipeline&&) = default;
    ~compilation_pipeline() = default;
    compilation_pipeline(const cli::cli_info& info, compilation_context&& context) : _m_cli_info{info}, _m_ctx{std::move(context)} {};
    void init() {
        if (!pipeline_short_circuit()) {
            add_stage(std::make_unique<monac::normalizer_stage>(_m_ctx));
            add_stage(std::make_unique<monac::preprocessor_stage>(_m_ctx));
            add_stage(std::make_unique<monac::lexer_stage>(_m_ctx));
            add_stage(std::make_unique<monac::parser_stage>(_m_ctx));
            add_stage(std::make_unique<monac::symbol_resolution_stage>(_m_ctx));
            return;
        }
        add_stage(std::make_unique<monac::normalizer_stage>(_m_ctx));
        if (needs_preprocessed()) add_stage(std::make_unique<monac::preprocessor_stage>(_m_ctx));
        if (needs_lexing()) add_stage(std::make_unique<monac::lexer_stage>(_m_ctx));
        if (needs_parsing()) add_stage(std::make_unique<monac::parser_stage>(_m_ctx));
        if (_m_cli_info.flags.is_set(cli::CLI_FLAGS::FLAG_SYM)) add_stage(std::make_unique<monac::symbol_resolution_stage>(_m_ctx));
    }
    int execute() {
        std::stringstream out_stream;

        while (!_m_process_q.empty()) {
            auto f = std::move(_m_process_q.front());
            _m_process_q.pop();
            try {
                f->execute();
            } catch (const parse_error_package& perr) {
                glob::log(glob::log_info::LOG_TYPE::ERROR, perr.what(), std::cerr);
                for (const auto& err : perr._m_errors) glob::log(glob::log_info::LOG_TYPE::ERROR, err, std::cerr);
                return EXIT_FAILURE;
            } catch (const symres_error_package& serr) {
                glob::log(glob::log_info::LOG_TYPE::ERROR, serr.what(), std::cerr);
                for (const auto& err : serr._m_errors) glob::log(glob::log_info::LOG_TYPE::ERROR, err, std::cerr);
                return EXIT_FAILURE;
            }
            if (pipeline_short_circuit())
                out_stream << f->info();
            if (!pipeline_short_circuit() && _m_process_q.empty())
                out_stream << f->info();
        }
        if (_m_cli_info.flags.is_set(cli::CLI_FLAGS::FLAG_OUTPUT)) {
            const std::string io_error = std::format("Error opening file for MONAC I/O: {}\n", _m_cli_info.output.c_str());
            std::ofstream ofs{_m_cli_info.output};
            if (!ofs.is_open()) return (glob::log(glob::log_info::LOG_TYPE::FATAL, io_error, std::cerr), EXIT_FAILURE);
            ofs << out_stream.rdbuf();
        } else
            glob::log(glob::log_info::LOG_TYPE::INFO, out_stream.str(), std::clog);
        return 0;
    };
};
}  // namespace monac

#endif