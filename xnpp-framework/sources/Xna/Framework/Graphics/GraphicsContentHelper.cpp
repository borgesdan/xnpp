#include "GraphicsContentHelper.hpp"
#include "Xna/Framework/Graphics/Graphics.hpp"
#include "Xna/Framework/Content/Content.hpp"
#include <Xna/CSharp/Exception.hpp>

namespace Xna {
	GraphicsDevice GraphicsContentHelper::GraphicsDeviceFromContentReader(ContentReader& contentReader) {
        auto iGraphicsDevice =  contentReader.ContentManager()->ServiceProvider()->GetService<IGraphicsDeviceService>();

        if (!iGraphicsDevice)
            throw CSharp::InvalidOperationException("NoGraphicsDeviceContent");

        auto graphicsDevice = iGraphicsDevice->GraphicsDevice();

        if(!graphicsDevice)
            throw CSharp::InvalidOperationException("NoGraphicsDeviceContent");

        const auto deviceProfile = GraphicsProfile::HiDef;
        const auto graphicsProfile = GraphicsProfile::HiDef; //TODO: Remover
        
        if (!GraphicsContentHelper::IsProfileCompatible(deviceProfile, graphicsProfile))
            throw CSharp::InvalidOperationException("BadXnbGraphicsProfile");

        return *graphicsDevice;
	}

    bool GraphicsContentHelper::IsProfileCompatible(GraphicsProfile deviceProfile, GraphicsProfile contentProfile) {
        switch (deviceProfile)
        {
        case GraphicsProfile::Reach:
            return contentProfile == GraphicsProfile::Reach;
        case GraphicsProfile::HiDef:
            return contentProfile == GraphicsProfile::Reach || contentProfile == GraphicsProfile::HiDef;
        default:
            return false;
        }
    }
}