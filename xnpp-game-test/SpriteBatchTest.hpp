#pragma once
#include <Xna/Framework.hpp>

namespace Xna {
	struct SpriteBathTest {
		void Load(SpriteBatch* sb, ContentManager* content) {
			spriteBatch = sb;

			texture = content->Load<Texture2D>("blocks");
			font = content->Load<SpriteFont>("Hud");
		}

		void Update(GameTime& gameTime) {

		}

		void Draw(GameTime& gameTime) {
			spriteBatch->Begin();
			spriteBatch->Draw(texture, Vector2::Zero(), Color::White(), nullptr, 0, Vector2::Zero(), Vector2(0.5f));
			spriteBatch->DrawString(font, "Teste de DrawString", Vector2(0, 399), Color::Black());
			spriteBatch->DrawString(font, "Teste de DrawString", Vector2(1,400), Color::Red());
			spriteBatch->End();
		}

		SpriteBatch* spriteBatch{nullptr};
		Texture2D texture{};
		SpriteFont font;
	};
}
