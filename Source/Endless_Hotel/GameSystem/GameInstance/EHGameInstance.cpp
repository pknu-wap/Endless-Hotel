// Copyright by 2025-2 WAP Game 2 team

#include "GameSystem/GameInstance/EHGameInstance.h"
#include "Asset/DataAsset/Level/PDA_Level.h"
#include "GameSystem/SaveGame/SaveManager.h"
#include <WorldPartition/DataLayer/DataLayerSubsystem.h>
#include <GameFramework/GameUserSettings.h>
#include <Internationalization/Internationalization.h>
#include <Kismet/KismetInternationalizationLibrary.h>

#pragma region Base

void UEHGameInstance::Init()
{
	Super::Init();

	auto* Settings = GEngine->GetGameUserSettings();
	Settings->LoadSettings();
	Settings->ApplySettings(false);

	auto Data_Setting = USaveManager::LoadData_Setting();
	static const TArray<FString> SupportedLanguages = { TEXT("en-US"), TEXT("ko-KR"), TEXT("ru"), TEXT("it"), TEXT("pt-BR"), TEXT("zh-Hans"), TEXT("es"), TEXT("ja") };
	FString TargetLanguage;

	switch (Data_Setting.Language)
	{
	case EOptionValue::English:
		TargetLanguage = TEXT("en-US");
		break;

	case EOptionValue::Korean:
		TargetLanguage = TEXT("ko-KR");
		break;

	case EOptionValue::Russian:
		TargetLanguage = TEXT("ru");
		break;

	case EOptionValue::Italian:
		TargetLanguage = TEXT("it");
		break;

	case EOptionValue::BrazilianPortuguese:
		TargetLanguage = TEXT("pt-BR");
		break;

	case EOptionValue::SimplifiedChinese:
		TargetLanguage = TEXT("zh-Hans");
		break;

	case EOptionValue::Spanish:
		TargetLanguage = TEXT("es");
		break;

	case EOptionValue::Japanese:
		TargetLanguage = TEXT("ja");
		break;
	}

	if (Data_Setting.bFirstAutoLocalization)
	{
		const FString OSLanguage = FPlatformMisc::GetDefaultLanguage();
		TargetLanguage = UKismetInternationalizationLibrary::GetSuitableCulture(SupportedLanguages, OSLanguage, TEXT("en-US"));

		int32 Index = SupportedLanguages.Find(TargetLanguage);
		Index = Index == INDEX_NONE ? 0 : Index;
		Data_Setting.Language = static_cast<EOptionValue>(19 + Index);
		Data_Setting.bFirstAutoLocalization = false;
	}

	USaveManager::SaveData_Setting(Data_Setting);
	UKismetInternationalizationLibrary::SetCurrentLanguage(TargetLanguage, false);
}

#pragma endregion

#pragma region Game

void UEHGameInstance::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(GetWorld(), 0), EQuitPreference::Quit, false);
}

#pragma endregion

#pragma region Data Layer

bool UEHGameInstance::SwitchDataLayer(const EMapDataLayer& TargetDataLayer, bool bNotifyDelegate)
{
	if (CurrentDataLayer == TargetDataLayer)
	{
		return false;
	}

	UDataLayerAsset* DLA_Active = GetDataLayerAsset(TargetDataLayer);
	UDataLayerAsset* DLA_Deactive = GetDataLayerAsset(CurrentDataLayer);

	UDataLayerSubsystem* Subsystem = GetWorld()->GetSubsystem<UDataLayerSubsystem>();

	UDataLayerInstance* DLI_Active = Subsystem->GetDataLayerInstance(DLA_Active);
	UDataLayerInstance* DLI_Deactive = Subsystem->GetDataLayerInstance(DLA_Deactive);

	Subsystem->SetDataLayerRuntimeState(DLI_Active, EDataLayerRuntimeState::Activated);
	Subsystem->SetDataLayerRuntimeState(DLI_Deactive, EDataLayerRuntimeState::Loaded);

	CurrentDataLayer = TargetDataLayer;

	if (bNotifyDelegate)
	{
		OnDataLayerChanged.Broadcast(CurrentDataLayer);
	}
	return true;
}

void UEHGameInstance::ActiveAdditionalDataLayer(const EMapDataLayer& TargetDataLayer, bool bActive)
{
	if (CurrentDataLayer == TargetDataLayer)
	{
		return;
	}

	UDataLayerSubsystem* Subsystem = GetWorld()->GetSubsystem<UDataLayerSubsystem>();
	UDataLayerAsset* DLA_Active = GetDataLayerAsset(TargetDataLayer);
	EDataLayerRuntimeState State = bActive ? EDataLayerRuntimeState::Activated : EDataLayerRuntimeState::Loaded;

	Subsystem->SetDataLayerInstanceRuntimeState(DLA_Active, State);
}

UDataLayerInstance* UEHGameInstance::GetDataLayerInstance(const EMapDataLayer& Target)
{
	UDataLayerAsset* Asset = GetDataLayerAsset(Target);
	if (!Asset)
	{
		return nullptr;
	}

	UDataLayerSubsystem* Subsystem = GetWorld() ? GetWorld()->GetSubsystem<UDataLayerSubsystem>() : nullptr;
	return Subsystem ? Subsystem->GetDataLayerInstance(Asset) : nullptr;
}

UDataLayerAsset* UEHGameInstance::GetDataLayerAsset(const EMapDataLayer& Target)
{
	switch (Target)
	{
	case EMapDataLayer::Lobby:
		return PDA_Map->DL_Lobby.LoadSynchronous();

	case EMapDataLayer::FireLobby:
		return PDA_Map->DL_FireLobby.LoadSynchronous();

	case EMapDataLayer::Hotel:
		return PDA_Map->DL_Hotel.LoadSynchronous();

	case EMapDataLayer::Fire:
		return PDA_Map->DL_Fire.LoadSynchronous();

	case EMapDataLayer::Maze:
		return PDA_Map->DL_Maze.LoadSynchronous();

	case EMapDataLayer::Choice:
		return PDA_Map->DL_Choice.LoadSynchronous();

	case EMapDataLayer::Eye:
		return PDA_Map->DL_Eye.LoadSynchronous();

	case EMapDataLayer::Hospital:
		return PDA_Map->DL_Hospital.LoadSynchronous();
	}

	return nullptr;
}

#pragma endregion