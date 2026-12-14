#include <Novice.h>
#include <numbers>
#include <imgui.h>

#include "Vector2.hpp"
#include "matrix4x4.hpp"
#include <algorithm>
#include "Quaternion.hpp"

#include <string>
#include <vector>

const char kWindowTitle[] = "LC1B_35_リョウ_ケン_ホウ";

struct Spherical {
	float radius;
	float theta;
	float phi;
};


Vector3 ToCartesian(const Spherical& spherical) {
	float rho = spherical.radius * cos(spherical.theta);
	float x = rho * cos(spherical.phi);
	float y = spherical.radius * sin(spherical.theta);
	float z = rho * sin(spherical.phi);
	return Vector3(x, y, z);
}

Spherical ToSpherical(const Vector3& p) {
	float r = std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z);
	if(r == 0.0f) {
		return Spherical{ 0.0f, 0.0f, 0.0f }; // Avoid division by zero
	}
	float sinTheta = std::clamp(p.y / r, -1.0f, 1.0f);
	float phi = 0.0f;
	if (p.x != 0.0f || p.z != 0.0f) {
		phi = std::atan2(p.z, p.x);
	}
	return Spherical{ r, std::asin(sinTheta), phi };

}

void MatrixScreenPrintf(int x, int y, const Matrix4x4& matrix, std::string s) {
	Novice::ScreenPrintf(x, y+0, s.c_str());
	Novice::ScreenPrintf(x, y+40, "(%.3f, %.3f, %.3f, %.3f)", matrix.m[0][0], matrix.m[0][1], matrix.m[0][2], matrix.m[0][3]);
	Novice::ScreenPrintf(x, y+60, "(%.3f, %.3f, %.3f, %.3f)", matrix.m[1][0], matrix.m[1][1], matrix.m[1][2], matrix.m[1][3]);
	Novice::ScreenPrintf(x, y+80, "(%.3f, %.3f, %.3f, %.3f)", matrix.m[2][0], matrix.m[2][1], matrix.m[2][2], matrix.m[2][3]);
	Novice::ScreenPrintf(x, y+100, "(%.3f, %.3f, %.3f, %.3f)", matrix.m[3][0], matrix.m[3][1], matrix.m[3][2], matrix.m[3][3]);
}

float f(float x) {
	return 0.125f * x * x * x + 0.25f * x * x;
}

float fPrime(float x) {
	return 0.375f * x * x + 0.5f * x;
}

Vector2 Bezier(const Vector2& p0, const Vector2& p1, const Vector2& p2, float t) {
	// Quadratic Bezier formula: B(t) = (1-t)^2 * P0 + 2(1-t)t * P1 + t^2 * P2
	float u = 1.0f - t;	
	return u * u * p0 + 2 * u * t * p1 + t * t * p2;
}

Vector2 BezierDerivative(const Vector2& p0, const Vector2& p1, const Vector2& p2, float t) {
	float u = 1.0f - t;
	return 2 * u * (p1 - p0) + 2 * t * (p2 - p1);
}

int worldToScreenX(float worldX) {
	return static_cast<int>(worldX * 240.0f + 440.f);
}

int worldToScreenY(float worldY) {
	return static_cast<int>(-worldY * 240.0f + 600.0f);
}

struct KeyframeVector3{
	Vector3 position;
	float time;
};

struct KeyframeQuaternion{
	Quaternion rotation;
	float time;
};

float lerp(float a, float b, float t) {
	return a + (b - a) * t;
}

Vector3 lerp(const Vector3& a, const Vector3& b, float t) {
	return Vector3::Add(Vector3::Multiply(1.0f - t, a), Vector3::Multiply(t, b));
}

Quaternion slerp(const Quaternion& a, const Quaternion& b, float t) {
	float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
	Quaternion bCopy = b;
	if (dot < 0.0f) {
		bCopy.x = -bCopy.x;
		bCopy.y = -bCopy.y;
		bCopy.z = -bCopy.z;
		bCopy.w = -bCopy.w;
		dot = -dot;
	}
	const float DOT_THRESHOLD = 0.9995f;
	if (dot > DOT_THRESHOLD) {
		return Quaternion(
			lerp(a.x, bCopy.x, t),
			lerp(a.y, bCopy.y, t),
			lerp(a.z, bCopy.z, t),
			lerp(a.w, bCopy.w, t)
		).Normalized();
	}
	float theta_0 = acos(dot);
	float theta = theta_0 * t;
	float sin_theta = sin(theta);
	float sin_theta_0 = sin(theta_0);
	float s0 = cos(theta) - dot * sin_theta / sin_theta_0;
	float s1 = sin_theta / sin_theta_0;
	return Quaternion(
		s0 * a.x + s1 * bCopy.x,
		s0 * a.y + s1 * bCopy.y,
		s0 * a.z + s1 * bCopy.z,
		s0 * a.w + s1 * bCopy.w
	).Normalized();
}

Vector3 CalculateValue(const std::vector<KeyframeVector3>& keyframes, float time) {
	if (keyframes.empty()) {
		return Vector3(0.0f, 0.0f, 0.0f);
	}
	if (time <= keyframes.front().time) {
		return keyframes.front().position;
	}
	if (time >= keyframes.back().time) {
		return keyframes.back().position;
	}
	for (size_t i = 0; i < keyframes.size() - 1; ++i) {
		const KeyframeVector3& kf1 = keyframes[i];
		const KeyframeVector3& kf2 = keyframes[i + 1];
		if (time >= kf1.time && time <= kf2.time) {
			float t = (time - kf1.time) / (kf2.time - kf1.time);
			return lerp(kf1.position, kf2.position, t);
		}
	}
	return Vector3(0.0f, 0.0f, 0.0f);
}

Quaternion CalculateValue(const std::vector<KeyframeQuaternion>& keyframes, float time) {
	if (keyframes.empty()) {
		return Quaternion(0.0f, 0.0f, 0.0f, 1.0f);
	}
	if (time <= keyframes.front().time) {
		return keyframes.front().rotation;
	}
	if (time >= keyframes.back().time) {
		return keyframes.back().rotation;
	}
	for (size_t i = 0; i < keyframes.size() - 1; ++i) {
		const KeyframeQuaternion& kf1 = keyframes[i];
		const KeyframeQuaternion& kf2 = keyframes[i + 1];
		if (time >= kf1.time && time <= kf2.time) {
			float t = (time - kf1.time) / (kf2.time - kf1.time);
			return slerp(kf1.rotation, kf2.rotation, t);
		}
	}
	return Quaternion(0.0f, 0.0f, 0.0f, 1.0f);
}



// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {

	// ライブラリの初期化
	Novice::Initialize(kWindowTitle, 1280, 720);

	// キー入力結果を受け取る箱
	char keys[256] = {0};
	char preKeys[256] = {0};

	std::vector<KeyframeVector3> keyframesPosition = {
		{ Vector3(-1.0f, 0.0f, 0.0f), 0.0f },
		{ Vector3(1.0f, 1.0f, 0.0f), 1.5f },
		{ Vector3(2.0f, 0.0f, 0.0f), 2.5f },
		{ Vector3(-1.0f, 0.0f, 0.0f), 3.0f }
	};

	std::vector<KeyframeQuaternion> keyframesRotation = {
		{ Quaternion(0.0f, 0.0f, 0.0f, 1.0f), 0.0f },
		{ Quaternion(0.0f, 1.0f, 0.0f, 1.0f).Normalized(), 1.5f },
		{ Quaternion(2.0f, 2.0f, 2.0f, 2.0f).Normalized(), 3.0f }
	};

	Vector3 currentPosition = keyframesPosition[0].position;
	Quaternion currentRotation = keyframesRotation[0].rotation;

	float timer = 0.0f;
	float deltaTime = 1.0f / 60.0f;
	float duration = keyframesPosition.back().time;

	bool isPlaying = true;
	bool isLooping = true;

	// ウィンドウの×ボタンが押されるまでループ
	while (Novice::ProcessMessage() == 0) {
		// フレームの開始
		Novice::BeginFrame();

		// キー入力を受け取る
		memcpy(preKeys, keys, 256);
		Novice::GetHitKeyStateAll(keys);

		///
		/// ↓更新処理ここから
		///
		
		if (isPlaying) {
			if (isLooping) {
				timer = std::fmod(timer + deltaTime, duration);
			} else {
				timer += deltaTime;
				if (timer > duration) {
					timer = duration;
					isPlaying = false;
				}
			}			

			currentPosition = CalculateValue(keyframesPosition, timer);
			currentRotation = CalculateValue(keyframesRotation, timer);
		}
		

		///
		/// ↑更新処理ここまで
		///

		///
		/// ↓描画処理ここから
		///
		

		ImGui::Begin("jump");
		if (ImGui::Button(isPlaying ? "Pause" : "Play")) {
			isPlaying = !isPlaying;
			if (isPlaying && timer >= duration) timer = 0.0f;
		}
		ImGui::SameLine();
		ImGui::Checkbox("Loop", &isLooping);
		ImGui::SliderFloat("speed", &timer, 0.0f, 3.0f);	
		ImGui::Separator();
		ImGui::Text("Translation: (%.3f, %.3f, %.3f)", currentPosition.x, currentPosition.y, currentPosition.z);
		ImGui::Text("Rotation: (%.3f, %.3f, %.3f, %.3f)", currentRotation.x, currentRotation.y, currentRotation.z, currentRotation.w);
		ImGui::End();			
		
		Vector3 previousPosition = keyframesPosition.begin()->position;
		for(auto& kf : keyframesPosition) {
			Novice::DrawEllipse(worldToScreenX(kf.position.x), worldToScreenY(kf.position.y), 5, 5, 0.0f, 0xFFFFFFFF, kFillModeSolid);
			Novice::DrawLine(worldToScreenX(previousPosition.x), worldToScreenY(previousPosition.y), worldToScreenX(kf.position.x), worldToScreenY(kf.position.y), 0xFFFFFFFF);
			previousPosition = kf.position;
		}

		Novice::DrawBox(worldToScreenX(currentPosition.x) - 25, worldToScreenY(currentPosition.y) - 25, 50, 50, 0.0f, 0xAAAAF0FF, kFillModeSolid);

		///
		/// ↑描画処理ここまで
		///

		// フレームの終了
		Novice::EndFrame();

		// ESCキーが押されたらループを抜ける
		if (preKeys[DIK_ESCAPE] == 0 && keys[DIK_ESCAPE] != 0) {
			break;
		}
	}

	// ライブラリの終了
	Novice::Finalize();
	return 0;
}
