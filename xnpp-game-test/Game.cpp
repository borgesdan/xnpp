#include <Xna/Framework.hpp>

#include "ModelAnim.hpp"
#include "SpriteBatchTest.hpp"
#include "CubeTest.hpp"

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

		modelAnimTest.Load(device, Content());
		spriteTest.Load(&spriteBatch, Content());
		cubeTest.Load(device, Content());
		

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

		modelAnimTest.Update(gameTime);
		spriteTest.Update(gameTime);
		cubeTest.Update(gameTime);

		base::Update(gameTime);
	}

	void Draw(Xna::GameTime& gameTime) override {	
		auto device = graphics.GraphicsDevice();
		device->Clear(Color::CornflowerBlue());	

		modelAnimTest.Draw(gameTime);
		spriteTest.Draw(gameTime);
		cubeTest.Draw(gameTime);

		base::Draw(gameTime);
	}

private:
	KeyboardState oldState{};
	KeyboardState curState{};

	Xna::GraphicsDeviceManager graphics;
	Xna::SpriteBatch spriteBatch{};

	ModelAnimTest modelAnimTest;
	SpriteBathTest spriteTest;
	CubeTest cubeTest;
};

int main()
{
	auto game1 = Game1();
	game1.Run();

	return 0;
}