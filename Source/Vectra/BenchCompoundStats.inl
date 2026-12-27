// RecomputePasteStats. A selector change only affects the next deposit.
// Exclude the collar and count the same painted pixels as the coverage meter.
int32 MetalPixels=0;
if (DiePainted>0)
{
    for (int32 Row=46;Row<=209;++Row)
    {
        const int32 RowStart=Row*PasteCanvasRes;
        for (int32 Col=46;Col<=209;++Col)
            MetalPixels+=int32(Mask[RowStart+Col]>=48 && Kind[RowStart+Col]==2);
    }
}
Def.AppliedMetalFraction=DiePainted ? float(MetalPixels)/float(DiePainted) : 0.f;
