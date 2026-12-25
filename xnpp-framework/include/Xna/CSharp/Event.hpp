#pragma once

#include <functional>
#include <vector>
#include <mutex>
#include <algorithm>
#include <type_traits>

namespace Xna {
    static constexpr int EVENT_INVALID_TOKEN_ID = 0;

    struct EventArgs {
        static const EventArgs& Empty() noexcept {
            static const EventArgs event = {};
            return event;
        }
    };

    // If T is already a reference (&) or a pointer (*), keep it as is.
    // Otherwise, assume const T& by default.
    template<typename T>
    using EventArgParam = std::conditional_t<
        std::is_reference_v<T> || std::is_pointer_v<T>,
        T,
        const T&
    >;

    template<typename TEventArgs>
    using EventHandler = std::function<void(void* sender, EventArgParam<TEventArgs> args)>;

    // Public Interface
    template<typename TEventArgs>
    class IEvent {
    public:
        virtual ~IEvent() = default;
        virtual int Add(const EventHandler<TEventArgs>& handler) = 0;
        virtual void Remove(int token) = 0;

        int operator+=(const EventHandler<TEventArgs>& handler) { return this->Add(handler); }
        void operator-=(int token) { this->Remove(token); }
    };

    // Internal Interface
    template<typename TEventArgs>
    class IEventInvoker {
    public:
        virtual ~IEventInvoker() = default;
        // Uses EventArgParam<TEventArgs> instead of a fixed const TEventArgs&
        virtual void Invoke(void* sender, EventArgParam<TEventArgs> args) = 0;
    };

    // Optimized Event class (Few listeners - n <= 10, per event)
    template<typename TEventArgs>
    class Event : public IEvent<TEventArgs>, public IEventInvoker<TEventArgs> {
    public:
        using Handler = EventHandler<TEventArgs>;

        Event() = default;

        // std::mutex is not copyable
        // We lock it explicitly for documentation purposes.
        Event(const Event&) = delete;
        Event& operator=(const Event&) = delete;

        // Allow safe movement of the event in memory
        Event(Event&& other) noexcept {
            std::lock_guard<std::mutex> lock(other.m_mutex);
            m_handlers = std::move(other.m_handlers);
            m_nextId = other.m_nextId;
        }

        Event& operator=(Event&& other) noexcept {
            if (this != &other) {
                std::unique_lock<std::mutex> lockThis(m_mutex, std::defer_lock);
                std::unique_lock<std::mutex> lockOther(other.m_mutex, std::defer_lock);
                std::lock(lockThis, lockOther); // Prevents deadlocks during movement

                m_handlers = std::move(other.m_handlers);
                m_nextId = other.m_nextId;
            }
            return *this;
        }        

        // Adds a handler and returns a unique identifier token
        int Add(const Handler& handler) override {
            std::lock_guard<std::mutex> lock(m_mutex);

            int id = ++m_nextId;
            m_handlers.push_back({ id, handler });

            return id;
        }

        // Removes a handler based on the token
        void Remove(int token) override {
            if (token <= EVENT_INVALID_TOKEN_ID)
                return;

            std::lock_guard<std::mutex> lock(m_mutex);

            auto it = std::find_if(m_handlers.begin(), m_handlers.end(),
                [token](const RegisteredHandler& rh) { return rh.id == token; });

            if (it != m_handlers.end()) {
                m_handlers.erase(it);
            }
        }        

        // Triggers the event in a way that is safe against reactive deadlocks
        void Invoke(void* sender, EventArgParam<TEventArgs> args) override {
            std::vector<Handler> handlersToInvoke;

            {
                std::lock_guard<std::mutex> lock(m_mutex);
                if (m_handlers.empty()) {
                    return;
                }

                handlersToInvoke.reserve(m_handlers.size());
                for (const auto& rh : m_handlers) {
                    if (rh.handler) {
                        handlersToInvoke.push_back(rh.handler);
                    }
                }
            }

            for (const auto& handler : handlersToInvoke) {
                handler(sender, args);
            }
        }

    private:
        struct RegisteredHandler {
            int id;
            Handler handler;
        };

        std::vector<RegisteredHandler> m_handlers;
        int m_nextId{ EVENT_INVALID_TOKEN_ID };
        mutable std::mutex m_mutex; // 'mutable' allows for locks within const functions, if necessary
    };    
}
