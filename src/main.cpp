#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unistd.h>
#include <utility>

#include "dump.hpp"
#include "ir_generator.hpp"
#include "parser.hpp"
#include "riscv_emitter.hpp"
#include "semantic.hpp"

namespace {

namespace fs = std::filesystem;

enum class OutputMode { Assembly, Tokens, Ast, IR };

struct DriverOptions {
    fs::path input;
    std::optional<fs::path> output;
    OutputMode mode = OutputMode::Assembly;
};

DriverOptions parseArguments(int argc, char* argv[]) {
    DriverOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument = argv[i];
        if (argument == "-O0") {
            continue;
        }
        if (argument == "-O1") {
            throw std::invalid_argument("Optimization level -O1 is not available yet");
        }
        if (argument == "-o") {
            if (options.output) {
                throw std::invalid_argument("Specify -o only once");
            }
            if (++i == argc || argv[i][0] == '\0' || argv[i][0] == '-') {
                throw std::invalid_argument("Expected an output path after -o");
            }
            options.output = argv[i];
        } else if (argument == "--tokens" || argument == "--ast" || argument == "--ir") {
            if (options.mode != OutputMode::Assembly) {
                throw std::invalid_argument("Specify only one dump mode");
            }
            if (argument == "--tokens") {
                options.mode = OutputMode::Tokens;
            } else if (argument == "--ast") {
                options.mode = OutputMode::Ast;
            } else {
                options.mode = OutputMode::IR;
            }
        } else {
            if (argument.empty() || argument.front() == '-') {
                throw std::invalid_argument("Unknown argument '" + std::string(argument) + "'");
            }
            if (!options.input.empty()) {
                throw std::invalid_argument("Specify exactly one source file");
            }
            options.input = argument;
        }
    }

    if (options.input.empty()) {
        throw std::invalid_argument("Expected a source file");
    }
    if (options.mode == OutputMode::Assembly && !options.output) {
        auto output = options.input;
        options.output = output.replace_extension(".s");
    } else if (options.mode != OutputMode::Assembly && options.output) {
        throw std::invalid_argument("-o requires assembly output mode");
    }
    return options;
}

std::string readSource(const fs::path& path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) {
        throw std::runtime_error("Cannot open source file '" + path.string() + "'");
    }

    const std::streamsize size = input.tellg();
    if (size < 0 || !input.seekg(0, std::ios::beg)) {
        throw std::runtime_error("Cannot read source file '" + path.string() + "'");
    }
    std::string source(static_cast<std::size_t>(size), '\0');
    if (!input.read(source.data(), size)) {
        throw std::runtime_error("Cannot read source file '" + path.string() + "'");
    }
    return source;
}

void writeAssembly(const fs::path& input, const fs::path& output, const std::string& assembly) {
    if (fs::exists(output) && fs::equivalent(input, output)) {
        throw std::runtime_error("Assembly output would overwrite source file '" + input.string() + "'");
    }

    // Stage the output beside its destination so publishing it is a single rename.
    auto temporaryPath = (output.parent_path() / ".ttc-XXXXXX").string();
    const int descriptor = ::mkstemp(temporaryPath.data());
    if (descriptor == -1) {
        throw std::runtime_error("Cannot create assembly output beside '" + output.string() + "'");
    }

    try {
        std::FILE* file = ::fdopen(descriptor, "wb");
        if (!file) {
            ::close(descriptor);
            throw std::runtime_error("Cannot open assembly output '" + output.string() + "' for writing");
        }
        const bool written = std::fwrite(assembly.data(), 1, assembly.size(), file) == assembly.size();
        const bool closed = std::fclose(file) == 0;
        if (!written || !closed) {
            throw std::runtime_error("Cannot write assembly output '" + output.string() + "'");
        }
        fs::rename(temporaryPath, output);
    } catch (...) {
        ::unlink(temporaryPath.c_str());
        throw;
    }
}

void runCompiler(const DriverOptions& options, std::ostream& out) {
    auto tokens = Lexer(readSource(options.input)).tokenize();
    if (options.mode == OutputMode::Tokens) {
        dumpTokens(tokens, out);
        return;
    }

    auto program = Parser(std::move(tokens)).parseProgram();
    if (options.mode == OutputMode::Ast) {
        dumpAst(program, out);
        return;
    }

    const auto symbols = SemanticAnalyzer().analyze(program);
    const auto ir = IRGenerator().generate(program, symbols);
    if (options.mode == OutputMode::IR) {
        dumpIR(ir, out);
        return;
    }

    writeAssembly(options.input, options.output.value(), RiscVEmitter().emit(ir));
}

}  // namespace

int main(int argc, char* argv[]) {
    DriverOptions options;
    try {
        options = parseArguments(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n'
                  << "Usage: ttc [-O0] [-o output.s | --tokens | --ast | --ir] source.cute\n";
        return 1;
    }

    try {
        runCompiler(options, std::cout);
    } catch (const CompileError& error) {
        const auto location = error.location();
        std::cerr << options.input.string() << ':' << location.line + 1 << ':' << location.column + 1
                  << ": " << error.what() << '\n';
        return 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
