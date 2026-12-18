#pragma once

#include <Xna/Framework/Audio/Audio.hpp>

namespace Xna {
	struct SoundEffect::Impl {
		LoopRegion loopInfo{};
		TimeSpan duration;
		std::string effectName;
		// Pool de instâncias reutilizáveis
		std::vector<std::unique_ptr<SoundEffectInstance>> instancePool;
		// Limite de sons simultâneos do mesmo efeito
		size_t maxPoolSize{ 16 };

		virtual ~Impl() = default;

		const std::string& Name() const {
			return effectName;
		}

		TimeSpan Duration() const {
			return duration;
		}

		void SetMaxPoolSize(size_t value) {
			maxPoolSize = value;
		}

		std::unique_ptr<SoundEffectInstance> CreateInstance() {
			return std::make_unique<SoundEffectInstance>();
		}

		virtual bool Play(float volume, float pitch, float pan) {
			SoundEffectInstance* availableInstance = nullptr;

			// 1. Procura uma instância livre (Stopped) no pool
			for (auto& instance : instancePool) {
				if (instance->State() == SoundState::Stopped) {
					availableInstance = instance.get();
					break;
				}
			}

			// 2. Se não encontrou nenhuma livre, cria uma nova se houver espaço no pool
			if (!availableInstance) {
				if (instancePool.size() >= maxPoolSize) {
					return false; // Limite atingido, ignora o som (comportamento padrão do XNA)
				}

				auto newInstance = CreateInstance();
				availableInstance = newInstance.get();
				instancePool.push_back(std::move(newInstance));
			}

			// 3. Configura os parâmetros e dispara o áudio
			availableInstance->Volume(volume);
			availableInstance->Pitch(pitch);
			availableInstance->Pan(pan);
			availableInstance->Play();

			return true;
		}

		virtual void StopAllPooled() {
			for (auto& instance : instancePool) {
				if (instance->State() != SoundState::Stopped) {
					instance->Stop();
				}
			}
		}

		virtual void Create(
			std::vector<uint8_t> format,
			std::vector<uint8_t> data,
			size_t offset,
			size_t count,
			size_t loopStart,
			size_t loopLength,
			TimeSpan duration) = 0;
	};
}

namespace Xna {
	struct SoundEffectInstance::Impl {
		bool m_looped{ false };
		float m_volume{ 1 };
		float m_pitch{ 0 };
		float m_pan{ 0 };
		Xna::SoundEffect* m_parentEffect;

		virtual ~Impl() = default;

		void SoundEffect(Xna::SoundEffect* value) {
			m_parentEffect = value;
		}

		virtual void AllocateVoice() = 0;
		virtual void Play() = 0;
		virtual void Stop() = 0;
		virtual void Pause() = 0;
		virtual void Resume() = 0;
		virtual SoundState State() const = 0;
		virtual void Volume(float value) { m_volume = value; }
		virtual void Pitch(float value) { m_pitch = value; }
		virtual void Pan(float value) { m_pan = value; }
		virtual void IsLooped(bool value) { m_looped = value; }
	};
}

namespace Xna {
	struct WavFile::Impl {
		std::optional<AudioFormat> format;
		std::optional<std::vector<uint8_t>> buffer;
		LoopRegion loop{};
		TimeSpan duration{};

		virtual ~Impl() = default;

		int32_t SampleLength() const noexcept {
			if (!buffer || !format || format->BlockAlign == 0) {
				return 0;
			}
			return static_cast<int32_t>(buffer->size() / format->BlockAlign);
		}

		virtual void Load(Stream* source) = 0;
	};
}