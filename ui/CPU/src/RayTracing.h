#include <glm/glm.hpp>
#include <QtWidgets/qwidget.h>
namespace ZsEngine
{
	// 材质 ID，存放在命中结果的 hitPos.w 里
	enum EMat
	{
		MAT_MISS   = -1,	// 未命中
		MAT_LIGHT  = 0,		// 天花板面光源（自发光）
		MAT_WHITE  = 1,		// 地板 / 天花板 / 后墙
		MAT_RED    = 2,		// 左墙
		MAT_GREEN  = 3,		// 右墙
		MAT_BOX_A  = 4,		// 长方体
		MAT_BOX_B  = 5,		// 正方体
		MAT_SPHERE = 6,		// 球体
		MAT_COUNT  = 7
	};

	class RayTracingWidget : public QWidget
	{
	public:
		RayTracingWidget() = default;
		RayTracingWidget(int width, int height);

		void LaunchRayTracing();
		void LaunchRayTracingSPP();

	protected:
		void paintEvent(QPaintEvent* event) override;
	private:
		QImage* _img;
		QImage* _imgSPP;
		int _width, _height;
		float _PI = 3.1415926f;
		int _sampleCount = 10;

		// ---- 康奈尔盒子 ----
		float _roomHalf  = 150.0f;	// 房间内壁半边长（内壁位于 ±150）
		float _wallThick = 2.0f;	// 墙板厚度

		// 天花板面光源
		glm::vec3 _lightPos, _lightSize;
		// 长方体（可绕 Y 轴旋转）
		glm::vec3 _boxAPos, _boxASize;	float _boxAYaw;
		// 正方体（可绕 Y 轴旋转）
		glm::vec3 _boxBPos, _boxBSize;	float _boxBYaw;
		// 旋转的 cos/sin 预计算（SDF 求值在热路径上，不能现算三角函数）
		float _boxACos, _boxASin;
		float _boxBCos, _boxBSin;
		// 球体（坐在正方体顶面）
		glm::vec3 _sphPos;				float _sphRadius;

		// 五面墙（都用扁盒表示）
		glm::vec3 _wallPos[5], _wallSize[5];
		int       _wallMat[5];

		// 每种材质的漫反射率（albedo），下标是 EMat
		glm::vec3 _albedo[MAT_COUNT];

		glm::vec3 Func_BRDF(int mat);
		glm::vec3 RandomDirection_PDF();
		glm::vec3 GetNormal_Sphere(const glm::vec3& p);
		float SDF_Box(const glm::vec3& p, const glm::vec3& center, const glm::vec3& halfSize);
		float SDF_BoxRotY(const glm::vec3& p, const glm::vec3& center, const glm::vec3& halfSize, float cosYaw, float sinYaw);
		float SDF_Sphere(const glm::vec3& center, const glm::vec3& p, float radius);
		glm::mat3 BuildTBN(const glm::vec3& N);

		// 求最近距离；matID 输出「最近的那个物体」的材质
		float EvalScene(const glm::vec3& p, int& matID);
		// 从 p 沿 normal 抬离一点再步进，避免自相交
		bool RayMarch(const glm::vec3& p, const glm::vec3& ray, glm::vec4& hitPos);

		// 每次反射 N 条
		glm::vec3 Func_Shading(const glm::vec3& p, const glm::vec3& wo, int mat, int depth);
		// 每次反射 1 条
		glm::vec3 Func_ShadingSPP(const glm::vec3& p, const glm::vec3& wo, int mat, int depth);
		glm::vec3 TracePrimaryRay(const glm::vec3& camOrigin, const glm::vec3& camDir);
		glm::vec3 TracePrimaryRaySPP(const glm::vec3& camOrigin, const glm::vec3& camDir);
		glm::vec3 CalcPixelRayDir(int x, int y);

	};



}
