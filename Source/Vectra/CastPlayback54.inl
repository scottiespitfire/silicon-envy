// The archive receiver owns historical calls. Keep replies and room dialogue
// mutually exclusive and derive their timing from the exact mastered line.
void AVectraLab::Hush54()
{
    if(auto* Old=Dialogue54.Get()) Old->FadeOut(.024f,0.f);
    PendingMessage54.Reset();
    bJobMessage54=false;
    Dialogue54.Reset();
    LinePCM54.Reset();
    LineKey54.Reset();
    bDialogue54=false;
    LineEnd54=0.;
}
// Transaction messages belong to the job. Leave a little air after the
// bell or payout and let the player start walking to the door during the line.
void AVectraLab::JobMessage54(const TCHAR* Key,float Delay)
{
    Hush54();
    PendingMessage54=Key;
    MessageAt54=GetWorld()->GetTimeSeconds()+Delay;
    bJobMessage54=true;
}
bool AVectraLab::Speaking54() const
{
    return bDialogue54 && LineKey54.StartsWith(TEXT("Sam"));
}
float AVectraLab::Mouth54() const
{
    if(!Speaking54() || !LinePCM54 || !Dialogue54.IsValid()) return 0.f;
    const int32 I=int32((GetWorld()->GetTimeSeconds()-LineStart54)*48000.);
    if(!LinePCM54->IsValidIndex(I)) return 0.f;
    float Power=0.f;
    const int32 Last=FMath::Min(I+1550,LinePCM54->Num());
    for(int32 J=I;J<Last;J+=12)
    {
        const float X=(*LinePCM54)[J]/32768.f;
        Power+=X*X;
    }
    return FMath::Clamp(FMath::Sqrt(Power*12.f/float(Last-I))*6.f,0.f,1.f);
}
void AVectraLab::Move54(FVector At)
{
    if(Speaking54() && Dialogue54.IsValid()) Dialogue54->SetWorldLocation(At);
}
bool AVectraLab::Speak54(const TCHAR* Key,FVector At)
{
    if(!Key || !*Key || bSettings || bTitle || !Mode || Mode->bCompanyPaused || Phone3D.CallPlaying ||
        (bAutomated && !bRouteAudio) || UGameplayStatics::IsGamePaused(GetWorld())) return false;
    if(LineKey54==Key && GetWorld()->GetTimeSeconds()<LineEnd54) return bDialogue54;
    const bool Local=FCString::Strncmp(Key,TEXT("Sam"),3)==0;
    const bool Phone=Key[0]=='J' && FCString::Strncmp(Key,TEXT("June"),4)!=0;
    if(Phone && (!bPhoneOpen || !JulesBehavior.HasMic())) return false;
    const bool Job=!Local && !Phone && PendingMessage54==Key;
    if(!Local && !Phone && !Job && Block48.Page<0) return false;
    auto Data=Vectra::Cast54::Samples(Key);
    if(!Data || Data->IsEmpty()) return false;
    Hush54();
    bJobMessage54=Job;
    LineKey54=Key;
    LineStart54=GetWorld()->GetTimeSeconds();
    const float Gain=bMuted ? 0.f : Vectra::DialogueGain54(GetWorld());
    LineEnd54=LineStart54+double(Data->Num())/48000.;
    if(Gain>0.f)
        Dialogue54=Vectra::Cast54::Play(GetWorld(),Key,Gain*(Local?.37f:.21f),Local?&At:nullptr);
    bDialogue54=Dialogue54.IsValid();
    if(bDialogue54) LinePCM54=Data;
    else if(Phone){ Hush54(); return false; }
    // Preserve captions even on a muted mix. No silent ducking or mouth motion.
    if(bAutomated) UE_LOG(LogTemp,Display,TEXT("CAST54 line=%s audible=%d duration=%.2f"),Key,int(bDialogue54),LineEnd54-LineStart54);
    if(bDialogue54) MixRadio();
    return bDialogue54;
}
void AVectraLab::Monitor54()
{
    if(bJobMessage54)
    {
        if(bTitle || bSettings || View!=EView::Walk || !Mode || Mode->bCompanyPaused || bAtGarage44 ||
           bPhoneOpen || bSaveFailed || Block48.Peek || Home.Decorating() || Entertainment.Console.IsOpen())
        { Hush54(); return; }
        if(!PendingMessage54.IsEmpty() && GetWorld()->GetTimeSeconds()>=MessageAt54)
        {
            const FString Key=PendingMessage54;
            Speak54(*Key);
            if(!PendingMessage54.IsEmpty()) Hush54();
        }
    }
    if(LineKey54.IsEmpty()) return;
    const bool Local=LineKey54.StartsWith(TEXT("Sam"));
    const bool Phone=LineKey54.StartsWith(TEXT("J")) && !LineKey54.StartsWith(TEXT("June"));
    if(bTitle || bSettings || View!=EView::Walk || !Mode || Mode->bCompanyPaused || Phone3D.CallPlaying ||
       GetWorld()->GetTimeSeconds()>=LineEnd54 || (bDialogue54 && (bMuted || !Dialogue54.IsValid())) ||
       (Local && !bAtGarage44) || (Phone && (!bPhoneOpen || !Phone3D.Calls || PhoneTab!=1 || Phone3D.JulesAnswer<0)) ||
       (!Phone && !Local && !bJobMessage54 && Block48.Page<0)) Hush54();
}
void AVectraLab::Subtitles54() const
{
    if(LineKey54.IsEmpty() || bTitle || bSettings || !Canvas) return;
    using namespace VectraUI;
    const float Scale54=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    const FStudioUI Ui54(Canvas,Canvas->SizeX*.5f-800*Scale54,Canvas->SizeY*.5f-450*Scale54,Scale54);
    const float Y=Block48.Page>=0 ? 812.f : 580.f;
    Ui54.Chip(302,Y,996,60,StudioInk.CopyWithNewOpacity(.95f));
    Ui54.Type(Vectra::Cast54::Speaker(*LineKey54),324,Y+30,18,StudioLime,700,0,138);
    Ui54.Type(Vectra::Cast54::Caption(*LineKey54),476,Y+30,21,StudioWhite,500,0,802);
}
