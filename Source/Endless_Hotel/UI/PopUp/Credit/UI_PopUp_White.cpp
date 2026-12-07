// Copyright by 2026-1 WAP Game 2 team

#include "UI/PopUp/Credit/UI_PopUp_White.h"
#include "UI/Controller/UI_Controller.h"

#pragma region Show

void UUI_PopUp_White::ShowWidget()
{
	Super::ShowWidget();

	FWidgetAnimationDynamicEvent AnimationFinished;
	AnimationFinished.BindDynamic(this, &ThisClass::OnFinishedAnimation);
	BindToAnimationFinished(WA_White, AnimationFinished);
	PlayAnimation(WA_White);
}

#pragma endregion

#pragma region Direction

void UUI_PopUp_White::OnFinishedAnimation()
{
	auto* UICon = GetGameInstance()->GetSubsystem<UUI_Controller>();
	UICon->CloseWidget();
}

#pragma endregion