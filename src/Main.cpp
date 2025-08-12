// ReSharper disable CppParameterMayBeConst
// ReSharper disable CppRedundantQualifier

#include <cstdlib>
#include <span>
#include <string>
#include <string_view>

#include <argparse/argparse.hpp>
#include <mdlpp/mdlpp.h>
#include <sourcepp/FS.h>
#include <steampp/steampp.h>
#include <vpkpp/vpkpp.h>

#include "Config.h"

#ifdef _WIN32
#define CP_UTF8 65001
extern "C" __declspec(dllimport) int __stdcall SetConsoleOutputCP(unsigned long);
#endif

namespace {

enum class CheckMDL {
	LOAD_FAIL,
	NOT_FOUND,
	FOUND,
};

[[nodiscard]] CheckMDL checkMDL(std::string_view vmtPath, std::span<const std::byte> mdlData) {
	mdlpp::MDL::MDL mdl;
	if (!mdl.open(mdlData.data(), mdlData.size())) {
		return CheckMDL::LOAD_FAIL;
	}

	for (const auto& dir : mdl.materialDirectories) {
		for (const auto& [name, flags] : mdl.materials) {
			const auto currentPath = std::filesystem::path{dir} / name;
			auto currentPathStr = currentPath.string();
			sourcepp::string::normalizeSlashes(currentPathStr, true, true);
			if (vmtPath == currentPathStr) {
				return CheckMDL::FOUND;
			}
		}
	}
	return CheckMDL::NOT_FOUND;
}

void searchDir(std::string_view path, std::string_view vmtPath) {
	for (const auto& file : std::filesystem::recursive_directory_iterator{path, std::filesystem::directory_options::skip_permission_denied}) {
		if (!file.is_regular_file()) {
			continue;
		}
		if (file.path().extension() == ".vpk") {
			auto pathEnd = file.path().string();
			pathEnd = pathEnd.substr(pathEnd.length() - 8);
			if (sourcepp::string::matches(pathEnd, "_%d%d%d.vpk")) {
				continue;
			}
			if (const auto vpk = vpkpp::PackFile::open(file.path().string())) {
				vpk->runForAllEntries([path, vmtPath, &file, &vpk](const std::string& entryPath, const vpkpp::Entry&) {
					if (!entryPath.ends_with(".mdl")) {
						return;
					}
					const auto mdlData = vpk->readEntry(entryPath);
					if (!mdlData) {
						return;
					}
					switch (::checkMDL(vmtPath, *mdlData)) {
						using enum CheckMDL;
						case LOAD_FAIL:
							std::cout << "Failed to open " << std::filesystem::relative(file.path(), path).string() << '/' << entryPath << std::endl;
							break;
						case NOT_FOUND:
							break;
						case FOUND:
							std::cout << std::filesystem::relative(file.path(), path).string() << '/' << entryPath << std::endl;
							break;
					}
				});
			} else {
				std::cout << "Failed to open " << file.path() << std::endl;
			}
		}
		if (file.path().extension() != ".mdl") {
			continue;
		}

		switch (::checkMDL(vmtPath, sourcepp::fs::readFileBuffer(file.path().string()))) {
			using enum CheckMDL;
			case LOAD_FAIL:
				std::cout << "Failed to open " << std::filesystem::relative(file.path(), path).string() << std::endl;
				break;
			case NOT_FOUND:
				break;
			case FOUND:
				std::cout << std::filesystem::relative(file.path(), path).string() << std::endl;
				break;
		}
	}
}

} // namespace

int main(int argc, const char* const argv[]) {
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8); // Set up console to show UTF-8 characters
	setvbuf(stdout, nullptr, _IOFBF, 1000); // Enable buffering so VS terminal won't chop up UTF-8 byte sequences
#endif

	argparse::ArgumentParser cli{PROJECT_NAME, PROJECT_VERSION, argparse::default_arguments::help};

#ifdef _WIN32
	// Add the Windows-specific ones because why not
	cli.set_prefix_chars("-/");
	cli.set_assign_chars("=:");
#endif

	std::string vmtPath;
	cli
		.add_argument("path")
		.metavar("VMT")
		.help("The path to the material models must reference.")
		.required()
		.store_into(vmtPath);

	std::string gameRoot;
	cli
		.add_argument("-g", "--game")
		.metavar("GAME")
		.help("The path to the game install root.")
		.store_into(gameRoot);

	int appID = 0;
	cli
		.add_argument("-a", "--appid")
		.metavar("APPID")
		.help("The appID of the game to search the assets of. Will try to find the game through Steam. --game takes precedence over this option if specified.")
		.scan<'d', int>()
		.default_value(appID).store_into(appID);

	static constexpr std::string_view PROGRAM_DETAILS{
		PROJECT_NAME_PRETTY " — version v" PROJECT_VERSION " — created by " PROJECT_ORGANIZATION_NAME " — licensed under MIT\n"
		"See the project README for more information.\n\n"
		"Want to report a bug or request a feature? Make an issue at " PROJECT_HOMEPAGE_URL "/issues"
	};

	cli.add_epilog(std::string{PROGRAM_DETAILS});

	try {
		cli.parse_args(argc, argv);

		sourcepp::string::normalizeSlashes(vmtPath, true, true);
		if (vmtPath.ends_with(".vmt")) {
			vmtPath.erase(vmtPath.size() - 4);
		}

		if (gameRoot.empty() && appID > 0) {
			const steampp::Steam steam;
			gameRoot = steam.getAppInstallDir(appID);
		}
		if (!gameRoot.empty()) {
			::searchDir(gameRoot, vmtPath);
		} else {
			throw std::runtime_error{"No game location or AppID was specified!"};
		}

	} catch (const std::exception& e) {
		if (argc > 1) {
			std::cerr << e.what() << '\n' << std::endl;
			std::cerr << "Run " << argv[0] << " with no arguments for usage information." << '\n' << std::endl;
		} else {
			std::cout << cli << std::endl;
		}
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}
