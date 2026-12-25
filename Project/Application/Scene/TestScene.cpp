#include "pch.h"
#include "TestScene.h"
#include "ImguiManager.h"
#include "PostProcess/PostEffectData.h"
#include "RandomGenerator.h"
#include "FPSCounter.h"
#include "Application/CollisionConfig.h"
#include "Application/Demo/IceDemo.h"
#include "Application/Demo/FructureDemo.h"
#include "Application/Demo/PBRDemo.h"
using namespace GameEngine;

TestScene::~TestScene() {}

TestScene::TestScene(const SceneContext& context)
	: SceneBase(context) {

    // 決定ボタンコマンドを追加
	GetInputCommand()->RegisterCommand("Decision", { KeyBinding{ DIK_SPACE, PressType::kTrigger },PadButtonBinding{ XINPUT_GAMEPAD_X, PressType::kTrigger } });
	GetInputCommand()->RegisterCommand("MoveUp", { KeyBinding{ DIK_F }});
	GetInputCommand()->RegisterCommand("MoveDown", { KeyBinding{ DIK_G }});
	GetInputCommand()->RegisterCommand("MoveLeft", { KeyBinding{ DIK_A },PadStickBinding{ PadSide::kLeft, {-1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_LEFT } });
	GetInputCommand()->RegisterCommand("MoveRight", { KeyBinding{ DIK_D },PadStickBinding{ PadSide::kLeft, {1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_RIGHT } });
	GetInputCommand()->RegisterCommand("MoveForward", { KeyBinding{ DIK_W },PadStickBinding{ PadSide::kLeft, {0.0f,1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_UP } });
	GetInputCommand()->RegisterCommand("MoveBack", { KeyBinding{ DIK_S },PadStickBinding{ PadSide::kLeft, {0.0f,-1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_DOWN } });
	// 破壊オブジェクトを元の姿へ戻す
	GetInputCommand()->RegisterCommand("Reassemble", { KeyBinding{ DIK_R, PressType::kTrigger } });

	// メインカメラの初期化
	mainCamera_ = std::make_unique<Camera>();
	mainCamera_->Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,1.0f,-15.0f} }, 1280, 720);
	mainCamera_->Update();

	// 背景画像を設定
	uint32_t skyboxGH = GetTextureManager()->GetHandleByName("grasslands_sunset_1k.dds");
	GetRenderQueue()->SetSkyboxTexture(skyboxGH);

	// プレイヤーモデルを生成
	model_ = GetModelManager()->GetNameByModel("walk.gltf");
	model_->SetDefaultIsEnableLight(true);
	model_->SetDefaultColor({ 1.0f,1.0f,1.0f,1.0f });
	world_.Initialize({ {2.0f,2.0f,2.0f},{0.0f,0.0f,0.0f},{2.0f,-1.0f,0.0f} });

	// アニメーションデータを取得する
	walkAnimationData_ = GetAnimationManager()->GetNameByAnimations("Walk");
	// アニメーションの再生を管理する
	walkAnimator_ = std::make_unique<Animator>();
	walkAnimator_->Initialize(model_, &walkAnimationData_["Armature|mixamo.com|Layer0"]);

	// 地面
	terrainModel_ = GetModelManager()->GetNameByModel("terrain.obj");
	terrainModel_->SetDefaultIsEnableLight(true);
	terrainModel_->SetDefaultColor({ 1.0f,1.0f,1.0f,1.0f });
	uint32_t grassGH = GetTextureManager()->GetHandleByName("grass.png");
	terrainModel_->SetDefaultTextureHandle(grassGH);
	terrainWorld_.Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,-4.0f,0.0f} });
	// 地面のノーマルマップを設定
	uint32_t normalGH = GetTextureManager()->GetHandleByName("testNormal_nrm.png");
	terrainModel_->SetDefaultNormalTexture(normalGH);

	// 中ポリゴン氷
	iceMiddleModel_ = GetModelManager()->GetNameByModel("ice_middlePolygon.gltf");
	iceMiddleModel_->SetDefaultIsEnableLight(true);
	iceMiddleModel_->SetDefaultColor({ 1.0f,1.0f,1.0f,0.9f });
	iceMiddleModel_->SetDefaultIOR(1.309f);
	iceMiddleWorld_.Initialize({ { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,2.0f,0.0f } });
	// 氷のデモ
	GetGameObjectManager()->AddObject<IceDemo>("IceDemo", iceMiddleModel_);

	// PBRのデモ
	auto* sphereModel = GetModelManager()->GetNameByModel("sphereShade.obj");
	GetGameObjectManager()->AddObject<PBRDemo>(sphereModel);

	text_ = std::make_unique<Text>(GetFontManager()->GetFont("Gisshiri"), "馬力強い馬にマタガーリ");
}

void TestScene::Initialize() {

}

void TestScene::Update() {

	if (GetInputCommand()->IsCommandActive("Decision")) { 
		//auto* colorGrading = GetPostEffectManager()->GetPostEffect<ColorGrading>("ColorGradingPass");
		//colorGrading->SetEnableGrayscale(false);
	}

	// カメラの更新処理
	mainCamera_->Update();

	world_.UpdateTransformMatrix();

	// アニメーションの更新処理
	walkAnimator_->ComputeUpdate();

	text_->Update();

	DebugUpdate();
}

void TestScene::DebugUpdate() {
#ifdef USE_IMGUI
	auto* light = GetRenderQueue()->GetLightManager();

	ImGui::Begin("test");

	ImGui::DragFloat3("lightDir", &dir_.x, 0.1f);
	ImGui::DragFloat("lightIntensity", &intensity_, 0.1f);
	ImGui::ColorEdit4("lightColor", &lightColor_.x);
	dir_.Normalize();

	light->SetDirectionalDirction(dir_);
	light->SetDirectionalIntensity(intensity_);
	light->SetDirectionalColor(lightColor_);
	ImGui::End();
#endif
}

void TestScene::Draw() {

	// 描画に使用するカメラを設定
	GetRenderQueue()->SetCamera(mainCamera_.get());

	// 地面を描画
	GetRenderQueue()->SubmitRaytracingModel(terrainModel_, terrainWorld_);

	// アニメーションモデル
	GetRenderQueue()->SubmitRaytracingModel(model_, world_);
}
