// LocalProject.cpp : Defines the entry point for the application.
//

#include <Xna/Framework.hpp>
#include <array>
#include <optional>
#include <iostream>

using namespace Xna;

class Game1 : public Xna::Game {
	using base = Xna::Game;
public:
	Game1() : Xna::Game(), graphics(this, Window(), Services()) {
		Content()->RootDirectory("Content");
	}

	void Initialize() override {
		graphics.PreferredBackBufferWidth(1280);
		graphics.PreferredBackBufferHeight(720);
		//graphics.IsFullScreen(true);
		graphics.ApplyChanges();
		base::Initialize();
	}

	void LoadContent() override {
		auto& device = *GraphicsDevice();

		spriteFont = Content()->Load<SpriteFont>("Hud");
		song = Content()->Load<Song>("Music");
		soundEffect = Content()->Load<SoundEffect>("GemCollected");

		spriteBatch = Xna::SpriteBatch(device);
		blocks = Content()->Load<Texture2D>("blocks");

		basicEffect.emplace(device);
		basicEffect->TextureEnabled(true);
		basicEffect->Texture(blocks);
		basicEffect->VertexColorEnabled(true); // Ativa multiplicação pela cor do vértice
		basicEffect->EnableDefaultLighting();

		// Configuração da Neblina (Fog) com a mesma cor do Clear()
		const Color fogColor = Color::CornflowerBlue();
		basicEffect->FogEnabled(true);
		basicEffect->FogColor(fogColor.ToVector3());
		basicEffect->FogStart(3.0f);  // Começa a 3 unidades da câmera
		basicEffect->FogEnd(10.0f);   // 100% coberto por neblina a 10 unidades

		const float aspectRatio = device.Viewport().AspectRatio();
		basicEffect->View(Matrix::CreateLookAt(
			Vector3(0.0f, 1.5f, 4.0f),
			Vector3::Zero(),
			Vector3::Up()
		));
		basicEffect->Projection(Matrix::CreatePerspectiveFieldOfView(
			MathHelper::ToRadians(45.0f),
			aspectRatio,
			0.1f,
			100.0f
		));

		CreateColoredCubeBuffers(device);		

		//m_model = Content()->Load<Model>("model/paladin");
		m_model = Content()->Load<Model>("ybot/model");
		m_boneTransforms.resize(m_model.Bones().size());
		m_model.CopyAbsoluteBoneTransformsTo(m_boneTransforms);

		std::cout << "Bones carregados: " << m_model.Bones().size() << "\n";
		/*for (const auto& bone : m_model.Bones()) {
			const ModelBone parent = bone.Parent();
			std::cout << "  [" << bone.Index() << "] " << bone.Name()
				<< " (Parent: " << (parent ? parent.Name() : "Root") << ")\n";
		}*/
		std::cout << "Meshes carregadas: " << m_model.Meshes().size() << "\n";
		
		MediaPlayer::Play(song);

		base::LoadContent();
	}

	void Update(Xna::GameTime& gameTime) override {
		oldState = curState;
		curState = Keyboard::GetState();

		if (curState.IsKeyDown(Keys::Space) && oldState.IsKeyUp(Keys::Space)) {
			//Exit();
			soundEffect.Play();
		}

		if (curState.IsKeyDown(Keys::Escape) && oldState.IsKeyUp(Keys::Escape)) {
			Exit();
		}

		if (curState.IsKeyDown(Keys::D) && oldState.IsKeyUp(Keys::D)) {
			graphics.ToggleFullScreen();
		}

		// Alterna recursos em tempo real para comparação visual
		if (curState.IsKeyDown(Keys::F) && oldState.IsKeyUp(Keys::F)) {
			basicEffect->FogEnabled(!basicEffect->FogEnabled());
		}
		if (curState.IsKeyDown(Keys::C) && oldState.IsKeyUp(Keys::C)) {
			basicEffect->VertexColorEnabled(!basicEffect->VertexColorEnabled());
		}
		if (curState.IsKeyDown(Keys::T) && oldState.IsKeyUp(Keys::T)) {
			basicEffect->TextureEnabled(!basicEffect->TextureEnabled());
		}

		const float dt = static_cast<float>(gameTime.ElapsedGameTime.TotalSeconds());
		totalTime += dt;

		base::Update(gameTime);
	}

	void Draw(Xna::GameTime& gameTime) override {
		auto& device = *GraphicsDevice();
		device.Clear(Color::CornflowerBlue());

		//Cube

		device.BlendState(BlendState::Opaque());
		device.DepthStencilState(DepthStencilState::Default());
		device.RasterizerState(RasterizerState::CullCounterClockwise());

		// Oscila o cubo no eixo Z entre +1.5 (perto/nítido) e -6.5 (longe/imerso na neblina)
		const float zOffset = -2.5f + std::cos(totalTime * 1.2f) * 4.0f;

		Matrix world =
			Matrix::CreateRotationY(totalTime) *
			Matrix::CreateRotationX(totalTime * 0.5f) *
			Matrix::CreateTranslation(0.0f, 0.0f, zOffset);

		basicEffect->World(world);

		device.SetVertexBuffer(vertexBuffer);
		device.Indices(indexBuffer);

		for (auto& pass : basicEffect->CurrentTechnique().Passes()) {
			pass.Apply();
			device.DrawIndexedPrimitives(PrimitiveType::TriangleList, 0, 0, 24, 0, 12);
		}

		//Model

		const Matrix view = Matrix::CreateLookAt(Vector3(0.0f, 100.0f, 250.0f), Vector3(0.0f, 90.0f, 0.0f), Vector3::Up());
		const Matrix projection = Matrix::CreatePerspectiveFieldOfView(
			MathHelper::ToRadians(45.0f),
			GraphicsDevice()->Viewport().AspectRatio(),
			1.0f,
			1000.0f
		);

		// Nota: Modelos do Mixamo vêm em centímetros (~180 unidades de altura).
		// Se quiser em metros (~1.8f), use Matrix::CreateScale(0.01f) ou passe Scale = 0.01f no ModelProcessor.
		world = Matrix::CreateRotationY(static_cast<float>(gameTime.TotalGameTime.TotalSeconds()));

		for (auto& mesh : m_model.Meshes()) {
			for (auto& effect : mesh.Effects()) {
				if (auto basicEffect = BasicEffect::TryCast(effect)) {
					basicEffect->World(m_boneTransforms[mesh.ParentBone().Index()] * world);
					basicEffect->View(view);
					basicEffect->Projection(projection);
					basicEffect->EnableDefaultLighting();
					basicEffect->PreferPerPixelLighting(true);
				}
			}
			mesh.Draw();
		}


		//Texture 2D

		spriteBatch.Begin();
		spriteBatch.DrawString(spriteFont, "Teste de DrawString", Vector2::Zero(), Color::White());
		spriteBatch.Draw(blocks, Vector2(0, 50), Color::White(), nullptr, 0, 0, 0.5f, SpriteEffects::None, 0);
		spriteBatch.End();

		base::Draw(gameTime);
	}

private:
	void CreateColoredCubeBuffers(Xna::GraphicsDevice& device) {
		const std::array<VertexPositionColorNormalTexture, 24> vertices = { {
				// Frente (+Z) - Vermelho
				{ Vector3(-0.5f, -0.5f,  0.5f), Color::Red(),     Vector3::Backward(), Vector2(0.0f, 1.0f) },
				{ Vector3(-0.5f,  0.5f,  0.5f), Color::Red(),     Vector3::Backward(), Vector2(0.0f, 0.0f) },
				{ Vector3(0.5f,  0.5f,  0.5f), Color::Red(),     Vector3::Backward(), Vector2(1.0f, 0.0f) },
				{ Vector3(0.5f, -0.5f,  0.5f), Color::Red(),     Vector3::Backward(), Vector2(1.0f, 1.0f) },

				// Trás (-Z) - Verde
				{ Vector3(0.5f, -0.5f, -0.5f), Color::Lime(),    Vector3::Forward(),  Vector2(0.0f, 1.0f) },
				{ Vector3(0.5f,  0.5f, -0.5f), Color::Lime(),    Vector3::Forward(),  Vector2(0.0f, 0.0f) },
				{ Vector3(-0.5f,  0.5f, -0.5f), Color::Lime(),    Vector3::Forward(),  Vector2(1.0f, 0.0f) },
				{ Vector3(-0.5f, -0.5f, -0.5f), Color::Lime(),    Vector3::Forward(),  Vector2(1.0f, 1.0f) },

				// Topo (+Y) - Azul
				{ Vector3(-0.5f,  0.5f,  0.5f), Color::Blue(),    Vector3::Up(),       Vector2(0.0f, 1.0f) },
				{ Vector3(-0.5f,  0.5f, -0.5f), Color::Blue(),    Vector3::Up(),       Vector2(0.0f, 0.0f) },
				{ Vector3(0.5f,  0.5f, -0.5f), Color::Blue(),    Vector3::Up(),       Vector2(1.0f, 0.0f) },
				{ Vector3(0.5f,  0.5f,  0.5f), Color::Blue(),    Vector3::Up(),       Vector2(1.0f, 1.0f) },

				// Base (-Y) - Amarelo
				{ Vector3(-0.5f, -0.5f, -0.5f), Color::Yellow(),  Vector3::Down(),     Vector2(0.0f, 1.0f) },
				{ Vector3(-0.5f, -0.5f,  0.5f), Color::Yellow(),  Vector3::Down(),     Vector2(0.0f, 0.0f) },
				{ Vector3(0.5f, -0.5f,  0.5f), Color::Yellow(),  Vector3::Down(),     Vector2(1.0f, 0.0f) },
				{ Vector3(0.5f, -0.5f, -0.5f), Color::Yellow(),  Vector3::Down(),     Vector2(1.0f, 1.0f) },

				// Esquerda (-X) - Ciano
				{ Vector3(-0.5f, -0.5f, -0.5f), Color::Cyan(),    Vector3::Left(),     Vector2(0.0f, 1.0f) },
				{ Vector3(-0.5f,  0.5f, -0.5f), Color::Cyan(),    Vector3::Left(),     Vector2(0.0f, 0.0f) },
				{ Vector3(-0.5f,  0.5f,  0.5f), Color::Cyan(),    Vector3::Left(),     Vector2(1.0f, 0.0f) },
				{ Vector3(-0.5f, -0.5f,  0.5f), Color::Cyan(),    Vector3::Left(),     Vector2(1.0f, 1.0f) },

				// Direita (+X) - Magenta
				{ Vector3(0.5f, -0.5f,  0.5f), Color::Magenta(), Vector3::Right(),    Vector2(0.0f, 1.0f) },
				{ Vector3(0.5f,  0.5f,  0.5f), Color::Magenta(), Vector3::Right(),    Vector2(0.0f, 0.0f) },
				{ Vector3(0.5f,  0.5f, -0.5f), Color::Magenta(), Vector3::Right(),    Vector2(1.0f, 0.0f) },
				{ Vector3(0.5f, -0.5f, -0.5f), Color::Magenta(), Vector3::Right(),    Vector2(1.0f, 1.0f) },
			} };

		const std::array<uint16_t, 36> indices = { {
			 0,  1,  2,   0,  2,  3,
			 4,  5,  6,   4,  6,  7,
			 8,  9, 10,   8, 10, 11,
			12, 13, 14,  12, 14, 15,
			16, 17, 18,  16, 18, 19,
			20, 21, 22,  20, 22, 23
		} };

		vertexBuffer = VertexBuffer(
			device,
			VertexPositionColorNormalTexture::VertexDeclaration,
			vertices.size(),
			BufferUsage::WriteOnly
		);
		vertexBuffer.SetData<VertexPositionColorNormalTexture>(vertices);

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
	float totalTime{ 0.0f };

	SpriteFont spriteFont{};
	Song song{};
	SoundEffect soundEffect{};

	Model m_model;
	std::vector<Matrix> m_boneTransforms;
};

int main()
{
	auto game1 = Game1();
	game1.Run();

	return 0;
}