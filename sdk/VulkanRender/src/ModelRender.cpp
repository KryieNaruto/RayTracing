#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>
#include <iostream>
#include "ModelRender.h"

namespace NAMESPACE_VKRENDER
{
	class ModelRenderPtr : BaseObjectPtr
	{
		friend ModelRender;
		std::string _path;
		
		bool LoadObjModel(const std::string& objPath)
		{
			tinyobj::attrib_t attrib;
			std::vector<tinyobj::shape_t> shapes;
			std::vector<tinyobj::material_t> materials;
			std::string warn, err;
			if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, objPath.c_str())) {
				throw std::runtime_error(warn + err);
			}
			return true;
		}
	};


	ModelRender::ModelRender(const std::string& objPath)
	{
		_ptr = new ModelRenderPtr();
		DECLARE_D(ModelRender);
		_D->_path = objPath;
		_D->LoadObjModel(objPath);
	}
}
