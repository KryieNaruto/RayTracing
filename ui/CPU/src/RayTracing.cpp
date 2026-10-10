#include "RayTracing.h"
#include <random>
#include <glm/glm.hpp>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/qpushbutton.h>
#include <QPainter>
#include <QLabel>

using namespace glm;

namespace ZsEngine
{

	vec3 RayTracingWidget::Func_BRDF(int mat)
	{
		// 朗伯材质：albedo / π
		if (mat < 0 || mat >= MAT_COUNT)
			return vec3(0.0f);
		return _albedo[mat] / _PI;
	}

	/*
	* 概率密度函数
	* pdf(ω) = 1/2Π dω,ω∈[0,2Π]
	* pdf(θ,φ) =  1/2Π sinθdθdφ,θ∈[0,Π/2]，φ∈[0,2Π]
	* pdf(θ)pdf(φ)dθdφ = 1/2Π sinθdθdφ
	* pdf(φ) = 1/2Π;pdf(θ) = sinθ
	* cdf(φ) = φ/2Π, [0,φ]
	* cdf(θ) = 1 - cosθ, [0,θ]
	*
	* φ = 2Π * cdf(φ);
	* cosθ = 1 - cdf(θ);
	*/
	vec3 RayTracingWidget::RandomDirection_PDF()
	{
		float CDF_phi = (rand() % 10000) / 10000.0f;
		float CDF_theta = (rand() % 10000) / 10000.0f;

		float phi = CDF_phi * 2 * _PI;
		float cosTheta = 1 - CDF_theta;
		float sinTheta = sqrt(1 - cosTheta * cosTheta);

		vec3 w;
		w.x = sinTheta * cos(phi);
		w.y = sinTheta * sin(phi);
		w.z = cosTheta;

		return normalize(w);
	}

	float RayTracingWidget::SDF_Box(const glm::vec3& p, const glm::vec3& center, const glm::vec3& halfSize)
	{
		vec3 q = abs(p - center) - halfSize;
		// 外部分 + 内部距离
		return length(max(q, vec3(0.0f))) + min(max(q.x, max(q.y, q.z)), 0.0f);
	}

	// 绕 Y 轴旋转的盒子：把点逆旋转到盒子局部坐标系，再求普通盒子 SDF
	float RayTracingWidget::SDF_BoxRotY(const glm::vec3& p, const glm::vec3& center, const glm::vec3& halfSize, float cosYaw, float sinYaw)
	{
		float c = cosYaw, s = sinYaw;
		vec3 q = p - center;
		vec3 lp = vec3(c * q.x - s * q.z, q.y, s * q.x + c * q.z);	// 绕 Y 逆旋 yaw
		return SDF_Box(lp, vec3(0.0f), halfSize);
	}

	float RayTracingWidget::SDF_Sphere(const vec3& sphereCenter, const vec3& p, float radius)
	{
		return length(sphereCenter - p) - radius;
	}

	mat3 RayTracingWidget::BuildTBN(const vec3& N)
	{
		// 随便找一个不和N共线的向量
		vec3 T = normalize(abs(N.y) < 0.99f ? vec3(0, 1, 0) : vec3(1, 0, 0));

		T = normalize(T - N * dot(T, N));
		vec3 B = cross(N, T);
		return mat3(T, B, N);
	}

	// 整个场景求最近距离，并输出最近物体的材质
	// 场景唯一求值入口：RayMarch / GetNormal 都必须只经由这里
	float RayTracingWidget::EvalScene(const vec3& p, int& matID)
	{
		// 光源
		float d = SDF_Box(p, _lightPos, _lightSize);
		int m = MAT_LIGHT;

		// 五面墙
		for (int i = 0; i < 5; i++)
		{
			float dd = SDF_Box(p, _wallPos[i], _wallSize[i]);
			if (dd < d)
			{
				d = dd;
				m = _wallMat[i];
			}
		}

		// 长方体
		float ddA = SDF_BoxRotY(p, _boxAPos, _boxASize, _boxACos, _boxASin);
		if (ddA < d)
		{
			d = ddA;
			m = MAT_BOX_A;
		}

		// 正方体
		float ddB = SDF_BoxRotY(p, _boxBPos, _boxBSize, _boxBCos, _boxBSin);
		if (ddB < d)
		{
			d = ddB;
			m = MAT_BOX_B;
		}

		// 球体
		float ddS = SDF_Sphere(_sphPos, p, _sphRadius);
		if (ddS < d)
		{
			d = ddS;
			m = MAT_SPHERE;
		}

		matID = m;
		return d;
	}

	vec3 RayTracingWidget::GetNormal_Sphere(const vec3& p)
	{
		auto EvalSceneLam = [&](vec3 pos)->float
			{
				int dummyMat = MAT_MISS;
				return EvalScene(pos, dummyMat);
			};
		float d0 = EvalSceneLam(p);
		const float eps = glm::max(1e-4f, d0 * 0.01f);

		float d1 = EvalSceneLam(p + eps * vec3(1, 1, 1));
		float d2 = EvalSceneLam(p + eps * vec3(1, -1, -1));
		float d3 = EvalSceneLam(p + eps * vec3(-1, 1, -1));
		float d4 = EvalSceneLam(p + eps * vec3(-1, -1, 1));

		// 权重必须与偏移一一对应（原来权重错位 + 多一个负号，导致法线 x 分量翻转）
		vec3 normal =
			vec3(1, 1, 1) * (d1 - d0) +
			vec3(1, -1, -1) * (d2 - d0) +
			vec3(-1, 1, -1) * (d3 - d0) +
			vec3(-1, -1, 1) * (d4 - d0);
		return normalize(normal);
	}

	bool RayTracingWidget::RayMarch(const vec3& p, const vec3& ray, vec4& hitPos)
	{
		float depth = 1e-3; // 防止传入点自相交！
		bool isHit = false;

		for (int i = 0;i < 64;i++)
		{
			vec3 pNew = p + depth * ray;
			int mat = MAT_MISS;
			float d = EvalScene(pNew, mat);
			depth += d;
			if (glm::abs(d) < 1e-3f)
			{
				hitPos = vec4(pNew, (float)mat);
				isHit = true;
				break;
			}
			else if (depth > 10000)
			{
				hitPos.w = -1;
				isHit = false;
				break;
			}
		}
		return isHit;
	}

	vec3 RayTracingWidget::Func_Shading(const vec3& p, const vec3& wo, int mat, int depth)
	{
		if (depth >= 3)
		{
			return vec3(0.0f);
		}

		vec3 Li = vec3(15.0f);
		float sampleFactory = 1.0f / _sampleCount;
		float pdf = 1.f / (2.f * _PI);
		vec3 brdf = Func_BRDF(mat);	// mat 是当前点自身的材质
		vec3 normal = GetNormal_Sphere(p);
		mat3 TBN = BuildTBN(normal);

		float Lr = 0.0f, Lg = 0.0f, Lb = 0.0f;
#pragma omp parallel for reduction(+:Lr,Lg,Lb)
		for (int i = 0;i < _sampleCount;i++)
		{
			vec3 wi_local = RandomDirection_PDF();
			// 半球坐标系 -> 世界坐标系;
			vec3 wi = TBN * wi_local;

			float cosTheta = dot(normal, wi);
			if (cosTheta < 0) continue;

			vec4 hitPos(0, 0, 0, -1);		// w : -1 未击中, >=0 材质ID
			if (!RayMarch(p, wi, hitPos)) continue;

			int matHit = (int)hitPos.w;
			vec3 c(0.0f);
			if (matHit == MAT_LIGHT)
				c = brdf * Li * cosTheta / pdf;
			else if (matHit >= 0)
				c = brdf * Func_Shading(vec3(hitPos), -wi, matHit, depth + 1) * cosTheta / pdf;

			c *= sampleFactory;
			Lr += c.r; Lg += c.g; Lb += c.b;
		}
		return vec3(Lr, Lg, Lb);
	}

	vec3 RayTracingWidget::Func_ShadingSPP(const glm::vec3& p, const glm::vec3& wo, int mat, int depth)
	{
		if (depth >= 3)
		{
			return vec3(0.0f);
		}

		// 有 P 的概率终止
		double r = (rand() % 10000) / 10000.0f;
		float P = 0.8;
		if (r > P) return vec3(0);

		vec3 Li = vec3(15.0f);
		vec3 Lo = vec3(0.0f);
		float pdf = 1.f / (2.f * _PI);
		vec3 brdf = Func_BRDF(mat);	// mat 是当前点自身的材质
		vec3 normal = GetNormal_Sphere(p);
		mat3 TBN = BuildTBN(normal);
		vec3 wi_local = RandomDirection_PDF();
		// 半球坐标系 -> 世界坐标系;
		vec3 wi = TBN * wi_local;
		float cosTheta = dot(normal, wi);
		if (cosTheta < 0) return Lo;

		vec4 hitPos(0, 0, 0, -1);		// w : -1 未击中, >=0 材质ID
		if (!RayMarch(p, wi, hitPos))
			return Lo;

		int matHit = (int)hitPos.w;
		if (matHit == MAT_LIGHT)
		{
			Lo += brdf * Li * cosTheta / pdf;
		}
		else if (matHit >= 0)
		{
			Lo += brdf * Func_ShadingSPP(vec3(hitPos), -wi, matHit, depth + 1) * cosTheta / pdf;
		}

		return Lo / P;
	}

	vec3 RayTracingWidget::TracePrimaryRaySPP(const glm::vec3& camOrigin, const glm::vec3& camDir)
	{
		// 相机在空气里，法线传零向量（不偏移）
		vec4 hitPos(0, 0, 0, (float)MAT_MISS);
		bool hit = RayMarch(camOrigin, camDir, hitPos);
		if (!hit)
		{
			return vec3(0.0f);	// 背景黑色
		}
		if ((int)hitPos.w == MAT_LIGHT)
		{
			return vec3(1.0f);
		}

		int mat = (int)hitPos.w;
		vec3 p = vec3(hitPos);
		vec3 normal = GetNormal_Sphere(p);
		mat3 TBN = BuildTBN(normal);

		int SPP = 100;
		vec3 brdf = Func_BRDF(mat);
		vec3 Li = vec3(15.0f);
		vec3 Lo = vec3(0.0f);
		float pdf = 1.f / (2.f * _PI);
		for (int i = 0; i < SPP; i++)
		{
			vec3 wi_local = RandomDirection_PDF();
			// 半球坐标系 -> 世界坐标系;
			vec3 wi = TBN * wi_local;

			float cosTheta = dot(normal, wi);
			if (cosTheta < 0) continue;

			vec4 hitPos2(0, 0, 0, (float)MAT_MISS);
			bool isHit = RayMarch(p, wi, hitPos2);
			if (!isHit)
				continue;

			int matHit = (int)hitPos2.w;
			if (matHit == MAT_LIGHT)
			{
				Lo += brdf * Li * cosTheta / pdf;
			}
			else if (matHit >= 0)
			{
				Lo += brdf * Func_ShadingSPP(vec3(hitPos2), -wi, matHit, 0) * cosTheta / pdf;
			}
		}

		return Lo / (float)SPP;
	}

	vec3 RayTracingWidget::TracePrimaryRay(const vec3& camOrigin, const vec3& camDir)
	{
		// 相机在空气里，法线传零向量（不偏移）
		vec4 hitPos(0, 0, 0, (float)MAT_MISS);
		bool hit = RayMarch(camOrigin, camDir, hitPos);
		if (!hit)
		{
			return vec3(0.0f);	// 背景黑色
		}
		if ((int)hitPos.w == MAT_LIGHT)
		{
			return vec3(1.0f);
		}

		int mat = (int)hitPos.w;
		// wo：交点→相机 = -camDir
		return Func_Shading(vec3(hitPos), -camDir, mat, 0);
	}

	vec3 RayTracingWidget::CalcPixelRayDir(int x, int y)
	{
		float aspect = (float)_width / _height;
		float fovRad = _PI / 6.0f;
		float u = ((float)x / _width) * 2.0f - 1.0f;
		float v = ((float)y / _height) * 2.0f - 1.0f;
		u *= aspect * tan(fovRad);
		v *= tan(fovRad);
		return normalize(vec3(u, -v, 1.0f));
	}

	RayTracingWidget::RayTracingWidget(int _width, int _height)
		:_width(_width),_height(_height)
	{
		_img = new QImage(_width, _height, QImage::Format_RGBA8888);
		_imgSPP = new QImage(_width, _height, QImage::Format_RGBA8888);
		_img->fill(Qt::white);
		_imgSPP->fill(Qt::white);

		// ---- 康奈尔盒子场景 ----
		_roomHalf = 150.0f;
		_wallThick = 2.0f;

		// 五面墙（扁盒，内壁位于 ±150，板中心往墙外侧偏 2）
		_wallPos[0] = vec3(0, -152, 0);		_wallSize[0] = vec3(152, 2, 152);	_wallMat[0] = MAT_WHITE;	// 地板
		_wallPos[1] = vec3(0, 152, 0);		_wallSize[1] = vec3(152, 2, 152);	_wallMat[1] = MAT_WHITE;	// 天花板
		_wallPos[2] = vec3(0, 0, 152);		_wallSize[2] = vec3(152, 152, 2);	_wallMat[2] = MAT_WHITE;	// 后墙
		_wallPos[3] = vec3(-152, 0, 0);		_wallSize[3] = vec3(2, 152, 152);	_wallMat[3] = MAT_RED;		// 左墙
		_wallPos[4] = vec3(152, 0, 0);		_wallSize[4] = vec3(2, 152, 152);	_wallMat[4] = MAT_GREEN;	// 右墙

		// 天花板面光源（y∈[146,150]，顶面贴着天花板）
		_lightPos = vec3(0, 148, 0);
		_lightSize = vec3(55, 2, 55);

		// 长方体（y∈[-150,10]，站在地板上）
		_boxAPos = vec3(-65, -70, -20);
		_boxASize = vec3(50, 80, 50);
		_boxAYaw = radians(20.0f);
		_boxACos = cos(_boxAYaw);
		_boxASin = sin(_boxAYaw);

		// 正方体（y∈[-150,-50]，站在地板上）
		_boxBPos = vec3(75, -100, 40);
		_boxBSize = vec3(50, 50, 50);
		_boxBYaw = radians(-15.0f);
		_boxBCos = cos(_boxBYaw);
		_boxBSin = sin(_boxBYaw);

		// 球体（球底 y=-50，正好切于正方体顶面）
		_sphPos = vec3(75, -20, 40);
		_sphRadius = 30.0f;

		// 经典康奈尔盒 albedo 表
		_albedo[MAT_LIGHT]  = vec3(0.0f);
		_albedo[MAT_WHITE]  = vec3(0.73f, 0.73f, 0.73f);
		_albedo[MAT_RED]    = vec3(0.63f, 0.065f, 0.05f);
		_albedo[MAT_GREEN]  = vec3(0.14f, 0.45f, 0.091f);
		_albedo[MAT_BOX_A]  = vec3(0.73f, 0.73f, 0.73f);
		_albedo[MAT_BOX_B]  = vec3(0.73f, 0.73f, 0.73f);
		_albedo[MAT_SPHERE] = vec3(0.73f, 0.73f, 0.73f);

		resize(_width, _height + 100);

		QVBoxLayout* lay = new QVBoxLayout();
		QPushButton* btn = new QPushButton("RayTracing");
		QPushButton* btnSPP = new QPushButton("RayTracing_SPP");
		QLabel* label = new QLabel;
		label->setFixedSize(_width, _height); // 一次性设置固定宽高，强制400*400
		label->setAlignment(Qt::AlignCenter);

		connect(btn, &QPushButton::clicked,this, [=](){
			static bool first = true;
			if (first)
			{
				first = !first;
				LaunchRayTracing();
			}
			QPixmap pix = QPixmap::fromImage(*_img);
			label->setPixmap(pix);
			_img->save("xxx.png");
		});

		connect(btnSPP, &QPushButton::clicked, this, [=]() {
			static bool first = true;
			if (first)
			{
				first = !first;
				LaunchRayTracingSPP();
			}
			QPixmap pix = QPixmap::fromImage(*_imgSPP);
			label->setPixmap(pix);
			_imgSPP->save("SPP.png");
			});


		lay->addWidget(btn);
		lay->addWidget(btnSPP);
		lay->addWidget(label);
		this->setLayout(lay);

	}

	void RayTracingWidget::LaunchRayTracing()
	{
		QImage* img = _img;
		if (!img || img->isNull())
			return;

		unsigned char* buf = img->bits();
		const int stride = img->bytesPerLine();
		const int w = img->width();
		const int h = img->height();

#pragma omp parallel for schedule(dynamic,1)
		for (int y = 0; y < h; y++)
		{
			unsigned char* line = buf + static_cast<ptrdiff_t>(y) * stride;
			for (int x = 0; x < w; x++)
			{
				const int off = x * 4;
				// 安全边界断言，debug模式直接捕获越界
				Q_ASSERT(off + 3 < stride);

				vec3 ro = { 0.0f, 0.0f, -300.0f };	// 退到房间外，五面墙才都进画幅
				vec3 rd = CalcPixelRayDir(x, y);
				vec3 color = TracePrimaryRay(ro, rd);
				color = glm::clamp(color, vec3(0.0f), vec3(1.0f));

				line[off + 0] = (uint8_t)(color.r * 255.0f);
				line[off + 1] = (uint8_t)(color.g * 255.0f);
				line[off + 2] = (uint8_t)(color.b * 255.0f);
				line[off + 3] = 255;
			}
		}
		update();
	}

	void RayTracingWidget::LaunchRayTracingSPP()
	{
		QImage* img = _imgSPP;
		if (!img || img->isNull())
			return;

		unsigned char* buf = img->bits();
		const int stride = img->bytesPerLine();
		const int w = img->width();
		const int h = img->height();

#pragma omp parallel for schedule(dynamic,1)
		for (int y = 0; y < h; y++)
		{
			unsigned char* line = buf + static_cast<ptrdiff_t>(y) * stride;
			for (int x = 0; x < w; x++)
			{
				const int off = x * 4;
				// 安全边界断言，debug模式直接捕获越界
				Q_ASSERT(off + 3 < stride);

				vec3 ro = { 0.0f, 0.0f, -300.0f };	// 退到房间外，五面墙才都进画幅
				vec3 rd = CalcPixelRayDir(x, y);
				vec3 color = TracePrimaryRaySPP(ro, rd);
				color = glm::clamp(color, vec3(0.0f), vec3(1.0f));

				line[off + 0] = (uint8_t)(color.r * 255.0f);
				line[off + 1] = (uint8_t)(color.g * 255.0f);
				line[off + 2] = (uint8_t)(color.b * 255.0f);
				line[off + 3] = 255;
			}
		}
		update();
	}

	void RayTracingWidget::paintEvent(QPaintEvent* event)
	{
		QWidget::paintEvent(event);
	}
}
