#include <Xna/Framework.hpp>

#include "ModelAnim.hpp"
#include "SpriteBatchTest.hpp"
#include "CubeTest.hpp"
#include "StarFoxShip.hpp"

using namespace Xna;

class Game1 : public Xna::Game {
	using base = Xna::Game;
public:
	Game1() : Xna::Game(), graphics(this, Window(), Services()) {
		Content()->RootDirectory("Content");
		graphics.PreferredBackBufferWidth(1280);
		graphics.PreferredBackBufferHeight(720);
	}

	void Initialize() override {
		
		//graphics.IsFullScreen(true);
		//graphics.ApplyChanges();

		starFoxShip.emplace(this);
		Components().Add(&starFoxShip.value());

		base::Initialize();
	}

	void LoadContent() override {
		auto device = graphics.GraphicsDevice();
		spriteBatch = Xna::SpriteBatch(*device);

		modelAnimTest.Load(device, Content());
		spriteTest.Load(&spriteBatch, Content());
		cubeTest.Load(device, Content());
		
		/*starFoxShip.emplace(this);
		starFoxShip->Initialize();*/

		base::LoadContent();
	}

	void Update(Xna::GameTime& gameTime) override {
		oldState = curState;
		curState = Keyboard::GetState();

		if (curState.IsKeyDown(Keys::Escape) && oldState.IsKeyUp(Keys::Escape)) {
			Exit();
		}

		if (curState.IsKeyDown(Keys::P) && oldState.IsKeyUp(Keys::P)) {
			graphics.ToggleFullScreen();
		}

		//modelAnimTest.Update(gameTime);
		//spriteTest.Update(gameTime);
		//cubeTest.Update(gameTime);

		base::Update(gameTime);
	}

	void Draw(Xna::GameTime& gameTime) override {	
		auto device = graphics.GraphicsDevice();
		device->Clear(Color::CornflowerBlue());	

		//modelAnimTest.Draw(gameTime);
		//spriteTest.Draw(gameTime);
		//cubeTest.Draw(gameTime);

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
	std::optional<StarFoxShip> starFoxShip;
};

int main()
{
	auto game1 = Game1();
	game1.Run();

	return 0;
}