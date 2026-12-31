#include <Xna/Framework.hpp>
#include <array>
#include <optional>
#include <iostream>
#include <memory>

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
		auto device = graphics.GraphicsDevice();
		spriteBatch = Xna::SpriteBatch(*device);

		m_model = Content()->Load<Model>("dance/model");
		m_boneTransforms.resize(m_model.Bones().size());
		m_model.CopyAbsoluteBoneTransformsTo(m_boneTransforms);

		std::cout << "Bones carregados: " << m_model.Bones().size() << "\n";
		std::cout << "Meshes carregadas: " << m_model.Meshes().size() << "\n";

		// Recupera o SkinningData armazenado no Tag do modelo (padrão XNA Skinned Model)
		if (auto* skinData = std::any_cast<SkinningData>(&m_model.Tag())) {
			m_skinningData = *skinData;
		}
		else if (auto* skinDataPtr = std::any_cast<std::shared_ptr<SkinningData>>(&m_model.Tag())) {
			if (*skinDataPtr) {
				m_skinningData = **skinDataPtr;
			}
		}

		if (m_skinningData.has_value()) {
			m_animationPlayer = std::make_unique<AnimationPlayer>(*m_skinningData);

			std::cout << "Clipes de animacao carregados: "
				<< m_skinningData->AnimationClips.size() << "\n";

			for (const auto& [name, clip] : m_skinningData->AnimationClips) {
				std::cout << " - " << name << " (" << clip.Keyframes.size() << " keyframes)\n";
			}

			// Inicia o primeiro clipe disponível (ou busque por nome, ex.: m_skinningData->AnimationClips.at("Idle"))
			if (!m_skinningData->AnimationClips.empty()) {
				const auto& firstClip = m_skinningData->AnimationClips.begin()->second;
				m_animationPlayer->StartClip(firstClip);
			}

			std::cout << "BindPose: " << m_skinningData->BindPose.size() << "\n";
			std::cout << "InverseBindPose: " << m_skinningData->InverseBindPose.size() << "\n";
			std::cout << "SkeletonHierarchy: " << m_skinningData->SkeletonHierarchy.size() << "\n";
		}
		else {
			std::cout << "Aviso: Modelo nao possui SkinningData no Tag.\n";
		}

		base::LoadContent();
	}

	void Update(Xna::GameTime& gameTime) override {
		oldState = curState;
		curState = Keyboard::GetState();

		if (curState.IsKeyDown(Keys::Escape) && oldState.IsKeyUp(Keys::Escape)) {
			Exit();
		}

		if (curState.IsKeyDown(Keys::D) && oldState.IsKeyUp(Keys::D)) {
			graphics.ToggleFullScreen();
		}

		// Atualiza a animação
		if (m_animationPlayer) {
			// Ajuste para o nome exato do método/campo de ticks do seu TimeSpan no xnpp
			const int64_t elapsedTicks = gameTime.ElapsedGameTime.Ticks();
						
			m_animationPlayer->Update(elapsedTicks, true, Matrix::Identity());			

			/*auto skinTransforms = m_animationPlayer->GetSkinTransforms();

			if (skinTransforms.size() > 10) {
				const auto& m = skinTransforms[10];
				std::cout << "Bone 10: " << m.M11 << ", " << m.M12 << ", " << m.M41 << ", " << m.M42 << "\n";
			}

			if (const auto* clip = m_animationPlayer->CurrentClip()) {
				std::cout << "elapsed=" << elapsedTicks
					<< " | cur=" << m_animationPlayer->CurrentTimeTicks()
					<< " | dur=" << clip->DurationTicks << "\n";
			}*/
		}

		base::Update(gameTime);
	}

	void Draw(Xna::GameTime& gameTime) override {
		auto device = graphics.GraphicsDevice();
		device->Clear(Color::CornflowerBlue());

		device->BlendState(BlendState::Opaque());
		device->DepthStencilState(DepthStencilState::Default());
		device->RasterizerState(RasterizerState::CullCounterClockwise());

		const Matrix view = Matrix::CreateLookAt(
			Vector3(0.0f, 100.0f, 250.0f),
			Vector3(0.0f, 90.0f, 0.0f),
			Vector3::Up()
		);
		const Matrix projection = Matrix::CreatePerspectiveFieldOfView(
			MathHelper::ToRadians(45.0f),
			GraphicsDevice()->Viewport().AspectRatio(),
			1.0f,
			1000.0f
		);

		auto world = Matrix::CreateRotationY(static_cast<float>(gameTime.TotalGameTime.TotalSeconds()));

		// Obtém as matrizes de skinning já calculadas no Update
		std::span<const Matrix> skinTransforms{};
		if (m_animationPlayer) {
			skinTransforms = m_animationPlayer->GetSkinTransforms();
		}

		for (auto& mesh : m_model.Meshes()) {
			for (auto& effect : mesh.Effects()) {
				if (auto skinnedEffect = SkinnedEffect::TryCast(effect)) {
					//XNPP_CLIENT_TRACE("Usando SkinnedEffect");
					if (!skinTransforms.empty()) {
						skinnedEffect->SetBoneTransforms(skinTransforms);
					}
					skinnedEffect->World(world);
					skinnedEffect->View(view);
					skinnedEffect->Projection(projection);
					skinnedEffect->EnableDefaultLighting();
				}
				//else if (auto basicEffect = BasicEffect::TryCast(effect)) {
				//	//XNPP_CLIENT_TRACE("Usando BasicEffect");
				//	basicEffect->World(m_boneTransforms[mesh.ParentBone().Index()] * world);
				//	basicEffect->View(view);
				//	basicEffect->Projection(projection);
				//	basicEffect->EnableDefaultLighting();
				//	basicEffect->PreferPerPixelLighting(true);
				//}
			}
			mesh.Draw();
		}

		base::Draw(gameTime);
	}

private:
	KeyboardState oldState{};
	KeyboardState curState{};

	Xna::GraphicsDeviceManager graphics;
	Xna::SpriteBatch spriteBatch{};

	Model m_model;
	std::vector<Matrix> m_boneTransforms;

	std::optional<SkinningData> m_skinningData;
	std::unique_ptr<AnimationPlayer> m_animationPlayer;
};

int main()
{
	auto game1 = Game1();
	game1.Run();

	return 0;
}