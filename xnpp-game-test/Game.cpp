// LocalProject.cpp : Defines the entry point for the application.
//

#include <Xna/Framework.hpp>
#include <crtdbg.h>
#include <array>
#include <optional>

using namespace Xna;

class Game1 : public Xna::Game {
	using base = Xna::Game;
public:
	Game1() : Xna::Game(), graphics(this) {
		Content()->RootDirectory("Content");
	}

	void BeginRun() override {
		graphics.Init();
	}

	void Initialize() override {
		graphics.PreferredBackBufferWidth(1280);
		graphics.PreferredBackBufferHeight(720);
		graphics.ApplyChanges();

		base::Initialize();
	}

	void LoadContent() override {
		auto& device = *GraphicsDevice();

		spriteBatch = Xna::SpriteBatch(device);
		blocks = Content()->Load<Texture2D>("blocks");

		// 1. Inicializa o BasicEffect com iluminação padrão e textura
		basicEffect = BasicEffect(device);
		basicEffect->TextureEnabled(true);
		basicEffect->Texture(blocks);
		basicEffect->EnableDefaultLighting();

		// Configura matrizes View e Projection
		const float aspectRatio = device.Viewport().AspectRatio();
		basicEffect->View(Matrix::CreateLookAt(
			Vector3(0.0f, 1.5f, 4.0f), // Posição da câmera
			Vector3::Zero(),           // Alvo (origem)
			Vector3::Up()              // Vetor Up
		));
		basicEffect->Projection(Matrix::CreatePerspectiveFieldOfView(
			MathHelper::ToRadians(45.0f),
			aspectRatio,
			0.1f,
			100.0f
		));

		// 2. Cria geometria de um cubo (24 vértices para normais e UVs por face)
		CreateCubeBuffers(device);

		base::LoadContent();
	}

	void Update(Xna::GameTime& gameTime) override {
		oldState = curState;
		curState = Keyboard::GetState();

		if (curState.IsKeyDown(Keys::Space) && oldState.IsKeyUp(Keys::Space)) {
			Exit();
		}

		// Rotaciona o cubo continuamente para validar iluminação e profundidade
		const float dt = static_cast<float>(gameTime.ElapsedGameTime.TotalSeconds());
		rotationAngle += dt;

		base::Update(gameTime);
	}

	void Draw(Xna::GameTime& gameTime) override {
		auto& device = *GraphicsDevice();
		device.Clear(Color::CornflowerBlue());

		// 3. Restaura estados 3D (SpriteBatch do frame anterior desativa o DepthBuffer)
		device.BlendState(BlendState::Opaque());
		device.DepthStencilState(DepthStencilState::Default());
		device.RasterizerState(RasterizerState::CullCounterClockwise());

		// Atualiza matriz World com rotação nos eixos Y e X
		const Matrix world = Matrix::Multiply(
			Matrix::CreateRotationY(rotationAngle),
			Matrix::CreateRotationX(rotationAngle * 0.5f)
		);
		basicEffect->World(world);

		device.SetVertexBuffer(vertexBuffer);
		device.Indices(indexBuffer);

		for (auto& pass : basicEffect->CurrentTechnique().Passes()) {
			pass.Apply();
			device.DrawIndexedPrimitives(PrimitiveType::TriangleList, 0, 0, 24, 0, 12);
		}

		// 4. Renderização 2D por cima da cena 3D
		/*spriteBatch.Begin();
		spriteBatch.Draw(blocks, Vector2(0, 0), Color::White());
		spriteBatch.End();*/

		base::Draw(gameTime);
	}

private:
	void CreateCubeBuffers(Xna::GraphicsDevice& device) {
		// 6 faces * 4 vértices = 24 vértices (permite normais nítidas em cada face)
		const std::array<VertexPositionNormalTexture, 24> vertices = { {
				// Frente (+Z)
				{ Vector3(-0.5f, -0.5f,  0.5f), Vector3::Backward(), Vector2(0.0f, 1.0f) },
				{ Vector3(-0.5f,  0.5f,  0.5f), Vector3::Backward(), Vector2(0.0f, 0.0f) },
				{ Vector3(0.5f,  0.5f,  0.5f), Vector3::Backward(), Vector2(1.0f, 0.0f) },
				{ Vector3(0.5f, -0.5f,  0.5f), Vector3::Backward(), Vector2(1.0f, 1.0f) },

				// Trás (-Z)
				{ Vector3(0.5f, -0.5f, -0.5f), Vector3::Forward(),  Vector2(0.0f, 1.0f) },
				{ Vector3(0.5f,  0.5f, -0.5f), Vector3::Forward(),  Vector2(0.0f, 0.0f) },
				{ Vector3(-0.5f,  0.5f, -0.5f), Vector3::Forward(),  Vector2(1.0f, 0.0f) },
				{ Vector3(-0.5f, -0.5f, -0.5f), Vector3::Forward(),  Vector2(1.0f, 1.0f) },

				// Topo (+Y)
				{ Vector3(-0.5f,  0.5f,  0.5f), Vector3::Up(),       Vector2(0.0f, 1.0f) },
				{ Vector3(-0.5f,  0.5f, -0.5f), Vector3::Up(),       Vector2(0.0f, 0.0f) },
				{ Vector3(0.5f,  0.5f, -0.5f), Vector3::Up(),       Vector2(1.0f, 0.0f) },
				{ Vector3(0.5f,  0.5f,  0.5f), Vector3::Up(),       Vector2(1.0f, 1.0f) },

				// Base (-Y)
				{ Vector3(-0.5f, -0.5f, -0.5f), Vector3::Down(),     Vector2(0.0f, 1.0f) },
				{ Vector3(-0.5f, -0.5f,  0.5f), Vector3::Down(),     Vector2(0.0f, 0.0f) },
				{ Vector3(0.5f, -0.5f,  0.5f), Vector3::Down(),     Vector2(1.0f, 0.0f) },
				{ Vector3(0.5f, -0.5f, -0.5f), Vector3::Down(),     Vector2(1.0f, 1.0f) },

				// Esquerda (-X)
				{ Vector3(-0.5f, -0.5f, -0.5f), Vector3::Left(),     Vector2(0.0f, 1.0f) },
				{ Vector3(-0.5f,  0.5f, -0.5f), Vector3::Left(),     Vector2(0.0f, 0.0f) },
				{ Vector3(-0.5f,  0.5f,  0.5f), Vector3::Left(),     Vector2(1.0f, 0.0f) },
				{ Vector3(-0.5f, -0.5f,  0.5f), Vector3::Left(),     Vector2(1.0f, 1.0f) },

				// Direita (+X)
				{ Vector3(0.5f, -0.5f,  0.5f), Vector3::Right(),    Vector2(0.0f, 1.0f) },
				{ Vector3(0.5f,  0.5f,  0.5f), Vector3::Right(),    Vector2(0.0f, 0.0f) },
				{ Vector3(0.5f,  0.5f, -0.5f), Vector3::Right(),    Vector2(1.0f, 0.0f) },
				{ Vector3(0.5f, -0.5f, -0.5f), Vector3::Right(),    Vector2(1.0f, 1.0f) },
			} };

		const std::array<uint16_t, 36> indices = { {
			 0,  1,  2,   0,  2,  3, // Frente
			 4,  5,  6,   4,  6,  7, // Trás
			 8,  9, 10,   8, 10, 11, // Topo
			12, 13, 14,  12, 14, 15, // Base
			16, 17, 18,  16, 18, 19, // Esquerda
			20, 21, 22,  20, 22, 23  // Direita
		} };

		vertexBuffer = VertexBuffer(
			device,
			VertexPositionNormalTexture::VertexDeclaration, // Sem ()
			vertices.size(),
			BufferUsage::WriteOnly
		);
		vertexBuffer.SetData<VertexPositionNormalTexture>(vertices);

		indexBuffer = IndexBuffer(
			device,
			IndexElementSize::SixteenBits,
			indices.size(),
			BufferUsage::WriteOnly
		);
		indexBuffer.SetData<uint16_t>(indices);
	}

private:
	KeyboardState oldState{};
	KeyboardState curState{};

	Xna::GraphicsDeviceManager graphics;
	Xna::SpriteBatch spriteBatch{};
	Texture2D blocks{ nullptr };

	std::optional<BasicEffect> basicEffect{};
	VertexBuffer vertexBuffer{ nullptr };
	IndexBuffer indexBuffer{ nullptr };
	float rotationAngle{ 0.0f };
};

int main()
{
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_CHECK_ALWAYS_DF);
	{
		auto game1 = Game1();
		game1.Run();
	}

	return 0;
}