#pragma once
#include "PreInclude.h"
#include <functional>
#include <vulkan/vulkan.h>
namespace NAMESPACE_VKRENDER
{
	class VULKAN_RENDER_API VulkanApplication : BaseObject
	{
	public:
		VulkanApplication(int width, int height, const std::string& title);

		void SetupUiImGui(const std::function<void()>& _uiFunc);
		void Run();
	};
}