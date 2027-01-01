#pragma once
#include <mmsystem.h>
#include "IPlayerCore.h"
#include "DllLib.h"

class CMciCore :
    public IPlayerCore, public CDllLib
{
    //使用动态加载的方式加载MCI的API，如果没有使用MCI内核，则不加载
    typedef MCIERROR(WINAPI *_mciSendCommandW)(MCIDEVICEID mciId, UINT uMsg, DWORD_PTR dwParam1, DWORD_PTR dwParam2);
    typedef BOOL(WINAPI *_mciGetErrorStringW)(MCIERROR mcierr, LPWSTR pszText, UINT cchText);

public:
    CMciCore();
    ~CMciCore();

    virtual void InitCore() override;
    virtual void UnInitCore() override;

    virtual std::wstring GetAudioType() override;
    virtual int GetChannels() override;
    virtual int GetFReq() override;
    virtual int GetBitrate() override;
    virtual std::wstring GetSoundFontName() override;

    virtual void Open(const wchar_t* file_path) override;
    virtual void Close() override;
    virtual void Play() override;
    virtual void Pause() override;
    virtual void Stop() override;
    virtual void SetVolume(int volume) override;
    virtual void SetSpeed(float speed) override;
    virtual void SetPitch(int pitch) override;
    virtual bool IsSpeedAvailable() override;
    virtual bool IsPitchAvailable() override;
    virtual bool SongIsOver() override;

    virtual int GetCurPosition() override;
    virtual int GetSongLength() override;
    virtual void SetCurPosition(int position) override;
    virtual void GetAudioInfo(const wchar_t* file_path, AudioInfo* audio_info, AudioTag* audio_tag) override;

    virtual bool IsMidi() override;
    virtual bool IsMidiConnotPlay() override;
    virtual std::wstring GetMidiInnerLyric() override;
    virtual MidiInfo GetMidiInfo() override;
    virtual bool MidiNoLyric() override;
    virtual PlayingState GetPlayingState() override;

    virtual void ApplyEqualizer(int channel, int gain) override;
    virtual void SetReverb(int mix, int time) override;
    virtual void ClearReverb() override;
    virtual void GetFFTData(float fft_data[FFT_SAMPLE]) override;

    virtual int GetErrorCode() override;
    virtual std::wstring GetErrorInfo(int error_code) override;
    virtual std::wstring GetErrorInfo() override;

    virtual PlayerCoreType GetCoreType() override { return PT_MCI; }

    virtual bool EncodeAudio(const std::wstring& src_file_path, const wstring& dest_file_path, EncodeFormat encode_format, void* encode_para, int dest_freq, EncodeAudioProc proc, int start_pos = 0, int end_pos = 0) override;
    virtual bool InitEncoder() override;
    virtual void UnInitEncoder() override;
    virtual bool IsFreqConvertAvailable() override;

private:
    void GetMidiPosition();
    int GetMciSongLength(MCIDEVICEID dev_id);
    int GetMciBitrate(MCIDEVICEID dev_id);
    DWORD GetMciPlayMode();
    MCIERROR QueryMciStatus(MCIDEVICEID dev_id, DWORD item, DWORD_PTR& value);
    MCIERROR SendMciCommand(UINT msg, DWORD_PTR flags = 0, DWORD_PTR param = 0);
    MCIERROR OpenMciDevice(const std::wstring& file_path, MCIDEVICEID& dev_id);
    MCIERROR CloseMciDevice(MCIDEVICEID dev_id);

    //Wine的mciqtz在暂停后可能把位置错误地向前推进，这里保存暂停/定位时的真实位置，恢复时用play from回到该位置
    DWORD m_wine_pending_pos{ 0 };
    bool m_wine_has_pending_pos{ false };

    virtual bool GetFunction() override;

private:
    std::wstring m_file_path;
    PlayingState m_playing{};
    std::wstring m_file_type;
    MCIDEVICEID m_mci_id{ 0 };

    MidiInfo m_midi_info;

    MCIERROR m_error_code{ 0 };

    _mciSendCommandW mciSendCommandW{ nullptr };
    _mciGetErrorStringW mciGetErrorStringW{ nullptr };
};
