#include <VulkanApplication.h>
#include <ModelRender.h>
#include <imgui.h>

void ImGuiDraw()
{
        ImGui::Begin("你好");

		if (ImGui::Button("加载模型"))
		{
			VulkanRender::ModelRender("bunny.obj");
		}


        ImGui::End();
}
int main(int argc,char* argv[])
{
	VulkanRender::VulkanApplication app(1920,1080,"RayTracy");
    app.SetupUiImGui(ImGuiDraw);
	app.Run();
	return 0;
}