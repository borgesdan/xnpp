#include <Xna/ContentPipeline/App.hpp>
#include <Xna/ContentPipeline/ContentCli.hpp>

int main(int argc, char* argv[]) {
	Xna::Pipeline::App::Register();
	return Xna::Pipeline::ContentCli::Run(argc, argv);
}