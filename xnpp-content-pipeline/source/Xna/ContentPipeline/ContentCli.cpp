#include "Xna/ContentPipeline/ContentCli.hpp"
#include "Xna/ContentPipeline/BuildContent.hpp"
#include "Xna/ContentPipeline/CompileItem.hpp"
#include "Xna/ContentPipeline/ConsoleColor.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace Xna::Pipeline {
	namespace {
		struct ContentProject {
			std::vector<CompileItem> CompileItems;
			std::vector<NoneItem> NoneItems;
		};

		bool LoadProjectFromFile(const std::filesystem::path& filePath, ContentProject& outProject) {
			std::ifstream file(filePath);
			if (!file.is_open()) {
				std::cerr << "Erro: Nao foi possivel abrir o arquivo " << filePath << std::endl;
				return false;
			}

			nlohmann::json j;
			try {
				file >> j;
			}
			catch (const nlohmann::json::parse_error& e) {
				std::cerr << "Erro de parse no JSON: " << e.what() << std::endl;
				return false;
			}

			if (j.contains("ItemGroups")) {
				const auto& jGroups = j["ItemGroups"];

				if (jGroups.contains("CompileItems")) {
					for (const auto& jItem : jGroups["CompileItems"]) {
						CompileItem item;
						item.Include = jItem.value("Include", "");
						item.Name = jItem.value("Name", "");
						item.Importer = jItem.value("Importer", "");
						item.Processor = jItem.value("Processor", "");
						outProject.CompileItems.push_back(std::move(item));
					}
				}

				if (jGroups.contains("NoneItems")) {
					for (const auto& jItem : jGroups["NoneItems"]) {
						NoneItem item;
						item.Include = jItem.value("Include", "");
						item.Name = jItem.value("Name", "");
						item.CopyToOutputDirectory = jItem.value("CopyToOutputDirectory", "");
						outProject.NoneItems.push_back(std::move(item));
					}
				}
			}

			return true;
		}

		std::string ToLower(std::string str) {
			std::transform(str.begin(), str.end(), str.begin(), ::tolower);
			return str;
		}

		TargetPlatform ParsePlatform(const std::string& str) {
			const std::string lowerStr = ToLower(str);
			if (lowerStr == "windows" || lowerStr == "win") return TargetPlatform::Windows;
			if (lowerStr == "linux" || lowerStr == "lin") return TargetPlatform::Linux;
			if (lowerStr == "mac" || lowerStr == "macos") return TargetPlatform::Mac;
			return TargetPlatform::CrossDesktop;
		}

		GraphicsProfile ParseProfile(const std::string& str) {
			if (ToLower(str) == "reach") return GraphicsProfile::Reach;
			return GraphicsProfile::HiDef;
		}

		void PrintHelp() {
			std::cout << "XNPP Content Pipeline CLI\n\n"
				<< "Usage: xnpp-content-cli [file.json] [options]\n\n"
				<< "Options:\n"
				<< "  -f, --file <path>        JSON project file (Required)\n"
				<< "  -p, --platform <target>  windows, linux, mac, crossdesktop (Default: crossdesktop)\n"
				<< "  -g, --profile <profile>  reach, hidef (Default: hidef)\n"
				<< "  -c, --compress           Enable asset compression (Default: false)\n"
				<< "  -l, --logger-dir <path>  Output directory for logs\n"
				<< "  -i, --inter-dir <path>   Output directory for intermediate files\n"
				<< "  -o, --output-dir <path>  Final output directory (Default: current directory)\n"
				<< "  -r, --rebuild            Force rebuild of all files\n"
				<< "  -h, --help               Show this help message\n";
		}
	}

	int ContentCli::Run(int argc, char* argv[]) {
		ConsoleColor::EnableVirtualTerminal();

		std::string filePath;
		TargetPlatform platform = TargetPlatform::CrossDesktop;
		GraphicsProfile profile = GraphicsProfile::HiDef;
		bool compress = false;
		std::string loggerDir;
		std::string intermediateDir;
		std::string outputDir;
		bool rebuild = false;

		for (int i = 1; i < argc; ++i) {
			std::string arg = argv[i];

			if (arg == "-h" || arg == "--help") {
				PrintHelp();
				return 0;
			}
			else if ((arg == "-f" || arg == "--file") && i + 1 < argc) {
				filePath = argv[++i];
			}
			else if ((arg == "-p" || arg == "--platform") && i + 1 < argc) {
				platform = ParsePlatform(argv[++i]);
			}
			else if ((arg == "-g" || arg == "--profile") && i + 1 < argc) {
				profile = ParseProfile(argv[++i]);
			}
			else if (arg == "-c" || arg == "--compress") {
				compress = true;
			}
			else if ((arg == "-l" || arg == "--logger-dir") && i + 1 < argc) {
				loggerDir = argv[++i];
			}
			else if ((arg == "-i" || arg == "--inter-dir") && i + 1 < argc) {
				intermediateDir = argv[++i];
			}
			else if ((arg == "-o" || arg == "--output-dir") && i + 1 < argc) {
				outputDir = argv[++i];
			}
			else if (arg == "-r" || arg == "--rebuild") {
				rebuild = true;
			}
			else if (filePath.empty() && arg[0] != '-') {
				filePath = arg;
			}
			else {
				std::cerr << ConsoleColor::Red
					<< "Invalid argument or missing parameter: " << arg
					<< ConsoleColor::Reset << std::endl;
				return 1;
			}
		}

		if (filePath.empty()) {
			std::cerr << ConsoleColor::Red
				<< "Error: JSON file not specified.\n\n"
				<< ConsoleColor::Reset;
			PrintHelp();
			return 1;
		}

		std::filesystem::path jsonPath(filePath);
		const auto rootDirectory = jsonPath.remove_filename();

		ContentProject project;
		std::cout << "Reading project file: " << filePath << "...\n";

		if (!LoadProjectFromFile(filePath, project)) {
			std::cerr << "Failed to load JSON file.\n";
			return 1;
		}

		ContentBuildLogger logger;
		std::cout << "Starting BuildContent for " << project.CompileItems.size() << " items...\n";

		try {
			BuildContent buildContent(
				logger,
				platform,
				profile,
				"",
				compress,
				rootDirectory,
				loggerDir,
				intermediateDir,
				outputDir,
				rebuild,
				project.CompileItems,
				project.NoneItems
			);

			if (buildContent.Execute()) {
				std::cout << "\nBuild completed successfully!\n";
				return 0;
			}
			std::cerr << "\nErrors occurred during the build.\n";
			return 1;
		}
		catch (const std::exception& ex) {
			std::cerr << "Exception:" << ex.what() << std::endl;
			return 1;
		}
	}
}