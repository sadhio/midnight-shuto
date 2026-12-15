#pragma once
#include "CoreMinimal.h"

// Stereo at 24 kHz. A diffuse wash plus short, randomly excited roof resonances.
struct FRainSynth
{
    FRandomStream Noise{81096};
    struct FChannel
    {
        float Air=0,Low=0,Last=0,Older=0,Resonance=1.8f;
    } Side[2];
    float Level=0,Filter=0;

    void Render(int16* Buffer,int Frames,float Rain,bool Inside,float Pace)
    {
        for(int I=0;I<Frames;++I)
        {
            Level+=(Rain-Level)*.00053f;
            Filter+=((Inside?1.f:0.f)-Filter)*.001f;
            const float Shared=Noise.FRand()*2-1;
            for(int J=0;J<2;++J)
            {
                auto& C=Side[J];
                const float White=.42f*Shared+.72f*(Noise.FRand()*2-1);
                C.Air+=(White-C.Air)*(.62f-.44f*Filter);
                C.Low+=(C.Air-C.Low)*.027f;
                const float R=Noise.FRand();
                float Tap=0;
                if(R<.0034f)
                {
                    const float Pitch=Noise.FRand();
                    const float Previous=C.Last;
                    C.Last=C.Older=0;
                    C.Resonance=1.976f*FMath::Cos(.19f+Pitch*.78f);
                    Tap=(.018f+.10f*FMath::Square(Noise.FRand()))*(.5f+Pitch)+Previous*.25f;
                }
                const float Drop=Tap+C.Resonance*C.Last-.977f*C.Older;
                C.Older=C.Last;
                C.Last=Drop;
                const float Wash=(C.Air-.66f*C.Low)*(.072f+.042f*Pace)+C.Low*.082f;
                const float Sample=Level*(Wash+Drop*(.22f+.44f*Filter));
                Buffer[2*I+J]=int16(FMath::Clamp(Sample,-.9f,.9f)*32767);
            }
        }
    }
};
