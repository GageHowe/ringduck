#include "ringduck.h"
#include "IPlug_include_in_plug_src.h"
#include "IControls.h"

ringduck::ringduck(const InstanceInfo& info)
: iplug::Plugin(info, MakeConfig(kNumParams, kNumPresets))
{
    SetChannelLabel(ERoute::kInput, 0, "Main L");
    SetChannelLabel(ERoute::kInput, 1, "Main R");
    SetChannelLabel(ERoute::kInput, 2, "SideChain L");
    SetChannelLabel(ERoute::kInput, 3, "SideChain R");

    GetParam(kGain)->InitGain("Gain");

    mMakeGraphicsFunc = [&]() {
        return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS, 1.);
        };

    mLayoutFunc = [&](IGraphics* pGraphics) {
        pGraphics->AttachCornerResizer(EUIResizerMode::Scale, false);
        pGraphics->AttachPanelBackground(COLOR_GRAY);
        pGraphics->LoadFont("Roboto-Regular", ROBOTO_FN);
        IRECT b = pGraphics->GetBounds().GetPadded(-10.f);
        IRECT s = b.ReduceFromRight(50.f);

        const IVStyle meterStyle = DEFAULT_STYLE.WithColor(kFG, COLOR_WHITE.WithOpacity(0.3f));
        pGraphics->AttachControl(mInputMeter = new IVPeakAvgMeterControl<4>(b.FracRectVertical(0.5, true), "Inputs", meterStyle, EDirection::Horizontal, { "Main L", "Main R", "SideChain L", "SideChain R" }), kCtrlTagInputMeter);
        pGraphics->AttachControl(mOutputMeter = new IVPeakAvgMeterControl<2>(b.FracRectVertical(0.5, false), "Outputs", meterStyle, EDirection::Vertical, { "Main L", "Main R" }), kCtrlTagOutputMeter);
        pGraphics->AttachControl(new IVSliderControl(s, kGain));
        };

}

#if IPLUG_DSP
void ringduck::OnIdle()
{
    mInputPeakSender.TransmitData(*this);
    mOutputPeakSender.TransmitData(*this);

    if (mSendUpdate)
    {
        if (GetUI())
        {
            if (mInputMeter) {
                mInputMeter->SetTrackName(0, mInputChansConnected[0] ? "Main L (Connected)" : "Main L (Not connected)");
                mInputMeter->SetTrackName(1, mInputChansConnected[1] ? "Main R (Connected)" : "Main R (Not connected)");
                mInputMeter->SetTrackName(2, mInputChansConnected[2] ? "SideChain L (Connected)" : "SideChain L (Not connected)");
                mInputMeter->SetTrackName(3, mInputChansConnected[3] ? "SideChain R (Connected)" : "SideChain R (Not connected)");
            }
            
            if (mOutputMeter) {
                mOutputMeter->SetTrackName(0, mOutputChansConnected[0] ? "Main L (Connected)" : "Main L (Not connected)");
                mOutputMeter->SetTrackName(1, mOutputChansConnected[1] ? "Main R (Connected)" : "Main R (Not connected)");
            }

            GetUI()->SetAllControlsDirty();
        }
        mSendUpdate = false;
    }
}
void ringduck::ProcessBlock(sample** inputs, sample** outputs, int nFrames)
{
    const double gain = GetParam(kGain)->DBToAmp();
    const int nChans = NOutChansConnected();
    for (int i = 0; i < 4; i++) {
        bool connected = IsChannelConnected(ERoute::kInput, i);
        if (connected != mInputChansConnected[i]) {
            mInputChansConnected[i] = connected;
            mSendUpdate = true;
        }
    }

    for (int i = 0; i < 2; i++) {
        bool connected = IsChannelConnected(ERoute::kOutput, i);
        if (connected != mOutputChansConnected[i]) {
            mOutputChansConnected[i] = connected;
            mSendUpdate = true;
        }
    }

    for (int s = 0; s < nFrames; s++) {
        for (int c = 0; c < nChans; c++) {
            outputs[c][s] = inputs[c][s] * gain;
        }
    }

    mInputPeakSender.ProcessBlock(inputs, nFrames, kCtrlTagInputMeter, 4, 0); // should be 4, but crashes
    mOutputPeakSender.ProcessBlock(outputs, nFrames, kCtrlTagOutputMeter, 2, 0);
}

void ringduck::OnActivate(bool enable)
{
    mSendUpdate = true;
}
void ringduck::OnReset()
{
    auto sr = GetSampleRate();
    mInputPeakSender.Reset(sr);
    mOutputPeakSender.Reset(sr);
}
void ringduck::GetBusName(ERoute direction, int busIdx, int nBuses, WDL_String& str) const
{
    if (direction == ERoute::kInput)
    {
        if (busIdx == 0)
            str.Set("Main Input");
        else
            str.Set("SideChain");
    }
    else
    {
        str.Set("Output");
    }
}
#endif
