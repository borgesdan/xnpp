#pragma once

#include <Xna/Macros/Api.hpp>

namespace Xna::Pipeline {
	struct XNPP_API ContentCli final {
		// Executa o parser de argumentos, lê o content.json e roda o BuildContent.
		// Espera que App::Register() (e eventuais registros customizados) já tenham sido chamados.
		static int Run(int argc, char* argv[]);

		ContentCli() = delete;
	};
}