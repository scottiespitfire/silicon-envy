// ArmRelay37 calls this only for a newly accepted run. The running fan
// supplies the spin-up, including after a saved run is restored.
void AVectraLab::PowerSound37()
{
    if(bMuted || bTitle || bSettings) return;
    Vectra::PlayFixture(GetWorld(),TEXT("Switch"),LabCenter,.30f,.96f);
}

void AVectraLab::FaultSound37()
{
    using namespace Vectra;
    if(bMuted || bTitle || bSettings || BenchFailState==EBenchFailReason::None || BenchFailDetail.IsEmpty()) return;
    // One physical event per trip. The monitor supplies the exact diagnosis.
    // Keep the ordinary fan coast, pass and payment paths independent.
    const auto Symptom=Outcome37.Fault.Metrics.Symptom;
    if(BenchFailState==EBenchFailReason::LiquidMetalShort)
        PlayFixture(GetWorld(),TEXT("Off"),LabCenter,.32f,1.27f);
    else if(BenchFailState==EBenchFailReason::ScorchedVRM || Symptom==EBenchSymptom::CoolerContact ||
            Symptom==EBenchSymptom::CoreHeat || Symptom==EBenchSymptom::MemoryHeat)
        PlayFixture(GetWorld(),TEXT("Off"),LabCenter,.27f,BenchFailTempC>102.f ? .72f : .82f);
    else if(Symptom==EBenchSymptom::ProcessorContact || Symptom==EBenchSymptom::MemoryContact)
        PlayFixture(GetWorld(),TEXT("Key"),LabCenter,.24f,.78f);
    else
        PlayFixture(GetWorld(),TEXT("Switch"),LabCenter,.20f,.72f);
}
