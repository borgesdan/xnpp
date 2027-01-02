<p align="left">
<img src="files/images/xnpp_logo5.png" alt="xnpp logo">
</p>

# xn++ (xnpp)

A Modern, Cross-Platform C++ Implementation of the Microsoft XNA 4.0 Framework.

`Xn++` is a high-performance game framework that brings the beloved XNA 4.0 API to the modern C++ ecosystem. Built with a focus on cross-platform compatibility and efficiency, it leverages a powerful tech stack: SDL3 for windowing and input, bgfx for agnostic graphics rendering, and miniaudio for robust sound management.

## Official site
Visit the official site for more information: [https://xnpp.danilo-bsto.workers.dev](https://xnpp.danilo-bsto.workers.dev)


## 📦 Project Structure

- `xnpp-framework`: A pure C++ library that replicates the XNA 4.0 API surface, allowing developers to use familiar patterns like Game, SpriteBatch, and GraphicsDevice. Also, it provides C++ implementations of essential C# classes and logic found in the original XNA 4.0 source, bridging the gap between managed and native code.
- `xnpp-content-pipeline`: A dedicated library containing the logic for processing game assets. It handles the compilation of textures, sound effects, music, and custom data formats into optimized binary files. 
It includes `xnpp-content-cli`, a command-line tool built on top of the content pipeline. It automates the asset build process, making it easy to integrate into CI/CD pipelines or CMake build workflows.

## 🛠 Tech Stack

- Language: Modern C++ (C++20/23)
- Graphics: [bgfx](https://github.com/bkaradzic/bgfx) (DirectX, Vulkan, Metal, OpenGL)
- Platform Layer: [SDL3](https://github.com/libsdl-org/SDL)
- Audio: [miniaudio](https://github.com/mackron/miniaudio)
- Package Management: [vcpkg](https://github.com/microsoft/vcpkg) & CMake

## 💻 Project samples

[https://github.com/borgesdan/XnppProjects](https://github.com/borgesdan/XnppProjects)

## 🗃 History

🔴 [xn65](https://github.com/borgesdan/xn65): First implementation of xnpp using DirectX 11 and the DirectX Tool Kit for graphics, and Windows APIs for audio management.

🟠 [xna-rust](https://github.com/borgesdan/rust-xna): A simple version of xn65 written in Rust with a DirectX 11 backend and Windows APIs, without the Content Pipeline implementation.

🟡 [xn65v2](https://github.com/borgesdan/Xn65v2): Later version of xn65, still using a DirectX 11 backend, with an initial implementation of the XNA 4.0 Content Pipeline.


## 📝 License

This project is under MIT license. See [LICENSE](LICENSE.md) for more details.
