#pragma once

#include <algorithm>
#include <span>
#include <vector>

#include <Xna/Framework/Framework.hpp>
#include <Xna/Framework/Game/Game.hpp>
#include <Xna/Framework/Graphics/Graphics.hpp>
#include <Xna/Framework/Input/Input.hpp>

class StarFoxShip final : public Xna::DrawableGameComponent {
public:
    explicit StarFoxShip(Xna::Game* game)
        : Xna::DrawableGameComponent(game) {}

    void Initialize() override {
        BuildGeometry();
        Xna::DrawableGameComponent::Initialize();
    }

    void Update(Xna::GameTime& gameTime) override {
        const float dt = static_cast<float>(gameTime.ElapsedGameTime.TotalSeconds());
        const auto kstate = Xna::Keyboard::GetState();

        // Rotação (Yaw, Pitch e Roll)
        if (kstate.IsKeyDown(Xna::Keys::Left) || kstate.IsKeyDown(Xna::Keys::A)) {
            m_yaw += m_rotationSpeed * dt;
        }
        if (kstate.IsKeyDown(Xna::Keys::Right) || kstate.IsKeyDown(Xna::Keys::D)) {
            m_yaw -= m_rotationSpeed * dt;
        }
        if (kstate.IsKeyDown(Xna::Keys::Up) || kstate.IsKeyDown(Xna::Keys::W)) {
            m_pitch += m_rotationSpeed * dt;
        }
        if (kstate.IsKeyDown(Xna::Keys::Down) || kstate.IsKeyDown(Xna::Keys::S)) {
            m_pitch -= m_rotationSpeed * dt;
        }
        if (kstate.IsKeyDown(Xna::Keys::Q)) {
            m_roll += m_rotationSpeed * dt;
        }
        if (kstate.IsKeyDown(Xna::Keys::E)) {
            m_roll -= m_rotationSpeed * dt;
        }

        // Aproximar e distanciar (Zoom da câmera)
        if (kstate.IsKeyDown(Xna::Keys::Add) || kstate.IsKeyDown(Xna::Keys::OemPlus) || kstate.IsKeyDown(Xna::Keys::Z)) {
            m_cameraDistance -= m_zoomSpeed * dt;
        }
        if (kstate.IsKeyDown(Xna::Keys::Subtract) || kstate.IsKeyDown(Xna::Keys::OemMinus) || kstate.IsKeyDown(Xna::Keys::X)) {
            m_cameraDistance += m_zoomSpeed * dt;
        }

        m_cameraDistance = Xna::MathHelper::Clamp(m_cameraDistance, m_minDistance, m_maxDistance);

        // Reset da visualização
        if (kstate.IsKeyDown(Xna::Keys::R)) {
            m_yaw = Xna::MathHelper::ToRadians(35.0f);
            m_pitch = Xna::MathHelper::ToRadians(15.0f);
            m_roll = 0.0f;
            m_cameraDistance = 12.0f;
        }

        // Atualiza matrizes
        const auto world =
            Xna::Matrix::CreateFromYawPitchRoll(m_yaw, m_pitch, m_roll);

        const auto view = Xna::Matrix::CreateLookAt(
            Xna::Vector3(0.0f, 0.0f, m_cameraDistance),
            Xna::Vector3::Zero(),
            Xna::Vector3::Up());

        const float aspect = Game()->GraphicsDevice()->Viewport().AspectRatio();
        const auto projection = Xna::Matrix::CreatePerspectiveFieldOfView(
            Xna::MathHelper::ToRadians(45.0f),
            aspect > 0.0f ? aspect : (16.0f / 9.0f),
            0.1f,
            100.0f);

        if (m_effect) {
            m_effect->World(world);
            m_effect->View(view);
            m_effect->Projection(projection);
        }
    }

    void Draw(Xna::GameTime& gameTime) override {
        auto* gd = Game()->GraphicsDevice();
        if (!gd || !m_effect || m_vertices.empty()) {
            return;
        }

        // CullNone garante que todas as faces da malha sejam visíveis ao rotacionar
        gd->RasterizerState(Xna::RasterizerState::CullNone());

        const int32_t primitiveCount = static_cast<int32_t>(m_vertices.size() / 3);
        const std::span<const Xna::VertexPositionColor> vertexSpan(m_vertices);

        for (auto& pass : m_effect->CurrentTechnique().Passes()) {
            pass.Apply();
            gd->DrawUserPrimitives<Xna::VertexPositionColor>(
                Xna::PrimitiveType::TriangleList,
                vertexSpan,
                0,
                primitiveCount);
        }
    }

protected:
    void LoadContent() override {
        auto* gd = Game()->GraphicsDevice();
        if (!gd) {
            return;
        }

        m_effect = std::make_unique<Xna::BasicEffect>(*gd);
        m_effect->VertexColorEnabled(true);
        m_effect->LightingEnabled(false);
    }

    void UnloadContent() override {
        m_effect.reset();
        m_vertices.clear();
    }

private:
    void AddTriangle(
        const Xna::Vector3& a,
        const Xna::Vector3& b,
        const Xna::Vector3& c,
        const Xna::Color& color) {
        m_vertices.emplace_back(a, color);
        m_vertices.emplace_back(b, color);
        m_vertices.emplace_back(c, color);
    }

    void BuildGeometry() {
        m_vertices.clear();

        // Paleta inspirada na Arwing (Star Fox)
        const Xna::Color white(235, 240, 245, 255);
        const Xna::Color lightGray(195, 205, 215, 255);
        const Xna::Color darkGray(110, 120, 135, 255);
        const Xna::Color arwingBlue(40, 95, 210, 255);
        const Xna::Color darkBlue(25, 55, 135, 255);
        const Xna::Color canopyColor(50, 170, 255, 255);
        const Xna::Color engineGlow(255, 140, 40, 255);
		
        const Xna::Color red_test = Xna::Color::Red();
		const Xna::Color blue_test = Xna::Color::Blue();

        // Pontos principais (bico apontando para -Z)
        const Xna::Vector3 nose(0.0f, 0.0f, -4.2f);
        const Xna::Vector3 bodyTop(0.0f, 0.65f, -0.3f);
        const Xna::Vector3 bodyBottom(0.0f, -0.45f, -0.3f);
        const Xna::Vector3 bodyLeft(-0.85f, 0.0f, 0.0f);
        const Xna::Vector3 bodyRight(0.85f, 0.0f, 0.0f);

        const Xna::Vector3 tailTop(0.0f, 0.35f, 2.2f);
        const Xna::Vector3 tailBottom(0.0f, -0.25f, 2.2f);
        const Xna::Vector3 tailLeft(-0.55f, 0.0f, 2.2f);
        const Xna::Vector3 tailRight(0.55f, 0.0f, 2.2f);

        // 1. Nariz / Fuselagem frontal
        AddTriangle(nose, bodyLeft, bodyTop, white);
        AddTriangle(nose, bodyTop, bodyRight, lightGray);
        AddTriangle(nose, bodyBottom, bodyLeft, darkGray);
        AddTriangle(nose, bodyRight, bodyBottom, darkGray);

        // 2. Fuselagem traseira
        AddTriangle(bodyTop, bodyLeft, tailLeft, white);
        AddTriangle(bodyTop, tailLeft, tailTop, lightGray);
        AddTriangle(bodyTop, bodyRight, tailRight, lightGray);
        AddTriangle(bodyTop, tailRight, tailTop, white);
        //AddTriangle(bodyTop, tailRight, bodyRight, lightGray);
        //AddTriangle(bodyTop, tailTop, bodyRight, white);

        AddTriangle(bodyBottom, tailLeft, bodyLeft, darkGray);
        AddTriangle(bodyBottom, tailBottom, tailLeft, darkGray);
        AddTriangle(bodyBottom, bodyRight, tailRight, darkGray);
        AddTriangle(bodyBottom, tailRight, tailBottom, darkGray);

        // 3. Cockpit (Canopy)
        const Xna::Vector3 canopyFront(0.0f, 0.42f, -1.6f);
        const Xna::Vector3 canopyBack(0.0f, 0.55f, 0.5f);
        const Xna::Vector3 canopyLeft(-0.38f, 0.35f, -0.3f);
        const Xna::Vector3 canopyRight(0.38f, 0.35f, -0.3f);

        AddTriangle(canopyFront, canopyLeft, canopyBack, canopyColor);
        AddTriangle(canopyFront, canopyBack, canopyRight, canopyColor);

        // 4. Asas principais (L = esquerda, R = direita)
        const Xna::Vector3 wingRootFrontL(-0.75f, 0.0f, -1.0f);
        const Xna::Vector3 wingRootBackL(-0.60f, 0.0f, 1.5f);
        const Xna::Vector3 wingTipL(-3.8f, -0.25f, 1.9f);
        const Xna::Vector3 wingMidL(-1.9f, 0.05f, 0.9f);

        const Xna::Vector3 wingRootFrontR(0.75f, 0.0f, -1.0f);
        const Xna::Vector3 wingRootBackR(0.60f, 0.0f, 1.5f);
        const Xna::Vector3 wingTipR(3.8f, -0.25f, 1.9f);
        const Xna::Vector3 wingMidR(1.9f, 0.05f, 0.9f);

        // Asa Esquerda (superior e inferior com faixa azul)
        AddTriangle(wingRootFrontL, wingTipL, wingMidL, white);
        AddTriangle(wingRootFrontL, wingMidL, wingRootBackL, lightGray);
        AddTriangle(wingMidL, wingTipL, wingRootBackL, arwingBlue);

        // Asa Direita
        AddTriangle(wingRootFrontR, wingMidR, wingTipR, white);
        AddTriangle(wingRootFrontR, wingRootBackR, wingMidR, lightGray);
        AddTriangle(wingMidR, wingRootBackR, wingTipR, arwingBlue);

        // 5. Estabilizadores verticais (G-Diffusers nas asas)
        const Xna::Vector3 finTopL(-2.1f, 0.95f, 1.4f);
        const Xna::Vector3 finFrontL(-1.9f, 0.05f, -0.2f);
        const Xna::Vector3 finBackL(-2.2f, -0.05f, 2.3f);

        const Xna::Vector3 finTopR(2.1f, 0.95f, 1.4f);
        const Xna::Vector3 finFrontR(1.9f, 0.05f, -0.2f);
        const Xna::Vector3 finBackR(2.2f, -0.05f, 2.3f);

        AddTriangle(finFrontL, finBackL, finTopL, arwingBlue);
        AddTriangle(finFrontR, finTopR, finBackR, arwingBlue);

        // Detalhes traseiros inferiores das asas
        AddTriangle(finFrontL, Xna::Vector3(-1.9f, -0.45f, 1.7f), finBackL, darkBlue);
        AddTriangle(finFrontR, finBackR, Xna::Vector3(1.9f, -0.45f, 1.7f), darkBlue);

        // 6. Turbina / Saída do motor traseiro
        AddTriangle(tailTop, tailLeft, tailBottom, engineGlow);
        AddTriangle(tailTop, tailBottom, tailRight, engineGlow);
    }

    std::unique_ptr<Xna::BasicEffect> m_effect;
    std::vector<Xna::VertexPositionColor> m_vertices;

    // Estado de visualização
    float m_yaw{ Xna::MathHelper::ToRadians(35.0f) };
    float m_pitch{ Xna::MathHelper::ToRadians(15.0f) };
    float m_roll{ 0.0f };
    float m_cameraDistance{ 12.0f };

    // Velocidades e limites
    float m_rotationSpeed{ 1.8f };
    float m_zoomSpeed{ 8.0f };
    float m_minDistance{ 4.5f };
    float m_maxDistance{ 30.0f };
};