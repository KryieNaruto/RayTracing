#pragma once
#ifdef VulkanRender_EXPORTS
#define VULKAN_RENDER_API _declspec(dllexport)
#else 
#define VULKAN_RENDER_API _declspec(dllimport)
#endif

#define NAMESPACE_VKRENDER VulkanRender

#include <memory>
#include <string>

#define DECLARE_D(Class) Class##Ptr* _D = (Class##Ptr*)(_ptr);

namespace NAMESPACE_VKRENDER
{
	class BaseObjectPtr {};

	class VULKAN_RENDER_API BaseObject
	{
	public:
		virtual ~BaseObject() { if (_ptr) delete _ptr; }
	protected:
		BaseObjectPtr* _ptr = nullptr;
	};
}