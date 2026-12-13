#include "crawler_cli.hpp"
#include "crawler_indexer.hpp"
#include "crawler_renderer.hpp"
#include "crawler_request.hpp"
#include "language_registry.hpp"
#include "mcp_protocol.hpp"
#include "mcp_server.hpp"
#include "path_guard.hpp"
#include "user_paths.hpp"

#include <iostream>
#include <sstream>
#include <string_view>

namespace {

constexpr int EXIT_OK = 0;
constexpr int EXIT_FAILED = 1;
constexpr int EXIT_USAGE = 2;

constexpr std::string_view USAGE =
    "Usage:\n"
    "  crawler <path> [queries...]   map a folder or file, or answer queries about it\n"
    "  crawler --check-lang <file>   show which language reads a file, every slot error, and the file's map\n"
    "  crawler --mcp                 serve the crawl tool to an agent over MCP (JSON-RPC on stdin and stdout)\n"
    "  crawler --version             print the version\n"
    "  crawler -h | --help           show this help\n";

}

int CrawlerCli::run(const std::vector<std::string>& args) {
    if (args.empty()) {
        return usage_error();
    }

    const std::string& first = args.front();
    bool is_help = first == "-h" || first == "--help";

    if (is_help) {
        std::cout << USAGE;

        return EXIT_OK;
    }
    if (first == "--check-lang") {
        return args.size() == 2 ? check_lang(args[1]) : usage_error();
    }
    if (args.size() == 1) {
        return run_flag(first);
    }

    return first.starts_with("--") ? usage_error() : crawl(args);
}

// The flags that take nothing after them; any other word is a path to crawl.
int CrawlerCli::run_flag(const std::string& flag) {
    if (flag == "--mcp") {
        McpServer::serve(std::cin, std::cout);

        return EXIT_OK;
    }
    if (flag == "--version") {
        std::cout << McpProtocol::SERVER_NAME << ' ' << McpProtocol::SERVER_VERSION << '\n';

        return EXIT_OK;
    }

    return flag.starts_with("--") ? usage_error() : crawl({flag});
}

// Every query after the path goes into one request, so the reply is exactly what the library returns.
int CrawlerCli::crawl(const std::vector<std::string>& args) {
    std::string joined_queries;

    for (size_t idx = 1; idx < args.size(); ++idx) {
        joined_queries += idx == 1 ? args[idx] : "\n" + args[idx];
    }

    std::cout << CrawlerRequest::run(args.front().c_str(), joined_queries.c_str()) << '\n';

    return EXIT_OK;
}

int CrawlerCli::check_lang(const std::string& raw_path) {
    std::error_code error;
    fs::path file_path = fs::absolute(raw_path, error).lexically_normal();

    if (PathGuard::is_forbidden(file_path)) {
        std::cerr << "Access to sensitive path blocked: " << raw_path << '\n';

        return EXIT_FAILED;
    }
    if (!fs::is_regular_file(file_path, error)) {
        std::cerr << "No such file: " << raw_path << '\n';

        return EXIT_FAILED;
    }

    print_language(file_path);
    std::vector<FileEntry*> entries = CrawlerIndexer::collect(file_path);

    if (entries.empty()) {
        std::cout << "not read: empty, binary or over the size limit\n";

        return EXIT_FAILED;
    }

    std::ostringstream map_stream;
    CrawlerRenderer::render_structural_map(entries, map_stream);
    std::cout << map_stream.str();

    return EXIT_OK;
}

void CrawlerCli::print_language(const fs::path& file_path) {
    const LanguageRegistry& registry = LanguageRegistry::instance();
    std::string extension = file_path.extension().string();
    bool is_known = registry.is_supported(extension);
    std::cout << "language: " << registry.spec_for(extension).name
              << (is_known ? "" : " (no language claims this extension, so it is read as plain text)") << '\n';
    std::cout << "slots: " << UserPaths::language_slots_dir().string() << '\n';

    for (const std::string& slot_error : registry.errors()) {
        std::cout << "slot error: " << slot_error << '\n';
    }
}

int CrawlerCli::usage_error() {
    std::cerr << USAGE;

    return EXIT_USAGE;
}
