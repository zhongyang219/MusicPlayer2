// LyricBatchDownloadDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "MusicPlayer2.h"
#include "LyricBatchDownloadDlg.h"
#include "SongDataManager.h"
#include "COSUPlayerHelper.h"
#include "IniHelper.h"
#include "SongInfoHelper.h"
#include "AutoLyricDownload.h"


// CLyricBatchDownloadDlg 对话框

IMPLEMENT_DYNAMIC(CLyricBatchDownloadDlg, CBaseDialog)

CLyricBatchDownloadDlg::CLyricBatchDownloadDlg(CWnd* pParent /*=NULL*/)
    : CBaseDialog(IDD_LYRIC_BATCH_DOWN_DIALOG, pParent)
{

}

CLyricBatchDownloadDlg::~CLyricBatchDownloadDlg()
{
}

CString CLyricBatchDownloadDlg::GetDialogName() const
{
    return _T("LyricBatchDownloadDlg");
}

bool CLyricBatchDownloadDlg::InitializeControls()
{
    wstring temp;
    if (theApp.m_general_setting_data.lyric_download_service == GeneralSettingData::LDS_AUTO)
        temp = theApp.m_str_table.LoadText(L"TITLE_LYRIC_BDL_AUTO");
    else if (theApp.m_general_setting_data.lyric_download_service == GeneralSettingData::LDS_QQMUSIC)
        temp = theApp.m_str_table.LoadText(L"TITLE_LYRIC_BDL_QQMUSIC");
    else
        temp = theApp.m_str_table.LoadText(L"TITLE_LYRIC_BDL");
    SetWindowTextW(temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_DL_OPT");
    SetDlgItemTextW(IDC_TXT_LYRIC_BDL_DL_OPT_STATIC, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_SKIP_ALREADY");
    SetDlgItemTextW(IDC_SKIP_EXIST_CHECK, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_SAVE_ENCODE_SEL");
    SetDlgItemTextW(IDC_TXT_LYRIC_BDL_SAVE_ENCODE_SEL_STATIC, temp.c_str());
    // IDC_COMBO1
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_WITH_TRANSLATION");
    SetDlgItemTextW(IDC_DOWNLOAD_TRASNLATE_CHECK2, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_SAVE_DIR_SEL");
    SetDlgItemTextW(IDC_TXT_LYRIC_BDL_SAVE_DIR_SEL_STATIC, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_SAVE_DIR_LYRIC");
    SetDlgItemTextW(IDC_SAVE_TO_LYRIC_FOLDER, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_SAVE_DIR_SONG");
    SetDlgItemTextW(IDC_SAVE_TO_SONG_FOLDER, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_SONG_LIST");
    SetDlgItemTextW(IDC_TXT_LYRIC_BDL_SONG_LIST_STATIC, temp.c_str());
    // IDC_SONG_LIST1
    temp = L"";
    SetDlgItemTextW(IDC_PROGRESS_BAR, temp.c_str());
    SetDlgItemTextW(IDC_INFO_STATIC, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_DL_START");
    SetDlgItemTextW(IDC_START_DOWNLOAD, temp.c_str());
    // IDCANCEL

    RepositionTextBasedControls({
        { CtrlTextInfo::L1, IDC_PROGRESS_BAR },
        { CtrlTextInfo::C0, IDC_INFO_STATIC },
        { CtrlTextInfo::R1, IDC_START_DOWNLOAD, CtrlTextInfo::W32 },
        { CtrlTextInfo::R2, IDCANCEL, CtrlTextInfo::W32 }
        });
    return true;
}

void CLyricBatchDownloadDlg::SaveConfig() const
{
    CIniHelper ini(theApp.m_config_path);
    ini.WriteInt(L"lyric_batch_download", L"save_as_utf8", static_cast<int>(m_save_code));
    ini.WriteBool(L"lyric_batch_download", L"download_translate", m_download_translate);
    ini.WriteBool(L"lyric_batch_download", L"save_to_song_folder", m_save_to_song_folder);
    ini.Save();
}

void CLyricBatchDownloadDlg::LoadConfig()
{
    CIniHelper ini(theApp.m_config_path);
    m_save_code = static_cast<CodeType>(ini.GetInt(L"lyric_batch_download", L"save_as_utf8", 1));
    m_download_translate = ini.GetBool(L"lyric_batch_download", L"download_translate", true);
    m_save_to_song_folder = ini.GetBool(L"lyric_batch_download", L"save_to_song_folder", true);
}

void CLyricBatchDownloadDlg::EnableControls(bool enable)
{
    m_skip_exist_check.EnableWindow(enable);
    m_save_code_combo.EnableWindow(enable);
    m_download_translate_chk.EnableWindow(enable);
    GetDlgItem(IDC_SAVE_TO_SONG_FOLDER)->EnableWindow(enable);
    if (m_lyric_path_not_exit)
        GetDlgItem(IDC_SAVE_TO_LYRIC_FOLDER)->EnableWindow(FALSE);
    else
        GetDlgItem(IDC_SAVE_TO_LYRIC_FOLDER)->EnableWindow(enable);
    GetDlgItem(IDC_START_DOWNLOAD)->EnableWindow(enable);
}

bool CLyricBatchDownloadDlg::SaveLyric(const wchar_t* path, const wstring& lyric_wcs, CodeType code_type, bool* char_cannot_convert)
{
    string lyric_str = CCommon::UnicodeToStr(lyric_wcs, code_type, char_cannot_convert);
    ofstream out_put{ path, std::ios::binary };
    if (out_put.fail())
        return false;
    out_put << lyric_str;
    out_put.close();
    return !out_put.fail();
}

void CLyricBatchDownloadDlg::DoDataExchange(CDataExchange* pDX)
{
    CBaseDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_SKIP_EXIST_CHECK, m_skip_exist_check);
    DDX_Control(pDX, IDC_COMBO1, m_save_code_combo);
    DDX_Control(pDX, IDC_SONG_LIST1, m_song_list_ctrl);
    DDX_Control(pDX, IDC_DOWNLOAD_TRASNLATE_CHECK2, m_download_translate_chk);
    DDX_Control(pDX, IDC_INFO_STATIC, m_info_static);
    DDX_Control(pDX, IDC_PROGRESS_BAR, m_progress_bar);
}


BEGIN_MESSAGE_MAP(CLyricBatchDownloadDlg, CBaseDialog)
    ON_BN_CLICKED(IDC_START_DOWNLOAD, &CLyricBatchDownloadDlg::OnBnClickedStartDownload)
    ON_BN_CLICKED(IDC_SKIP_EXIST_CHECK, &CLyricBatchDownloadDlg::OnBnClickedSkipExistCheck)
    ON_WM_DESTROY()
    ON_CBN_SELCHANGE(IDC_COMBO1, &CLyricBatchDownloadDlg::OnCbnSelchangeCombo1)
    ON_BN_CLICKED(IDC_DOWNLOAD_TRASNLATE_CHECK2, &CLyricBatchDownloadDlg::OnBnClickedDownloadTrasnlateCheck2)
    ON_MESSAGE(WM_BATCH_DOWNLOAD_COMPLATE, &CLyricBatchDownloadDlg::OnBatchDownloadComplate)
    ON_MESSAGE(WM_BATCH_DOWNLOAD_PROGRESS, &CLyricBatchDownloadDlg::OnBatchDownloadProgress)
    ON_WM_CLOSE()
    ON_BN_CLICKED(IDC_SAVE_TO_SONG_FOLDER, &CLyricBatchDownloadDlg::OnBnClickedSaveToSongFolder)
    ON_BN_CLICKED(IDC_SAVE_TO_LYRIC_FOLDER, &CLyricBatchDownloadDlg::OnBnClickedSaveToLyricFolder)
END_MESSAGE_MAP()


// CLyricBatchDownloadDlg 消息处理程序


BOOL CLyricBatchDownloadDlg::OnInitDialog()
{
    CBaseDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化
    SetIcon(IconMgr::IconType::IT_Download_Batch, FALSE);
    SetIcon(IconMgr::IconType::IT_Download_Batch, TRUE);
    SetButtonIcon(IDC_START_DOWNLOAD, IconMgr::IconType::IT_Download_Batch);

    CenterWindow();

    LoadConfig();

    //设置列表控件主题颜色
    //m_song_list_ctrl.SetColor(theApp.m_app_setting_data.theme_color);

    //初始化控件的状态
    m_skip_exist_check.SetCheck(m_skip_exist);
    m_save_code_combo.AddString(_T("ANSI"));
    m_save_code_combo.AddString(_T("UTF-8"));
    m_save_code_combo.SetCurSel(static_cast<int>(m_save_code));
    m_download_translate_chk.SetCheck(m_download_translate);
    if (m_save_to_song_folder)
        ((CButton*)GetDlgItem(IDC_SAVE_TO_SONG_FOLDER))->SetCheck(TRUE);
    else
        ((CButton*)GetDlgItem(IDC_SAVE_TO_LYRIC_FOLDER))->SetCheck(TRUE);
    //判断歌词文件夹是否存在
    bool lyric_path_exist = CCommon::FolderExist(theApp.m_lyric_setting_data.AbsoluteLyricPath());
    if (!lyric_path_exist)		//如果歌词文件不存在，则禁用“保存到歌词文件夹”单选按钮，并强制选中“保存到歌曲所在目录”
    {
        ((CButton*)GetDlgItem(IDC_SAVE_TO_LYRIC_FOLDER))->EnableWindow(FALSE);
        ((CButton*)GetDlgItem(IDC_SAVE_TO_LYRIC_FOLDER))->SetCheck(FALSE);
        ((CButton*)GetDlgItem(IDC_SAVE_TO_SONG_FOLDER))->SetCheck(TRUE);
        m_save_to_song_folder = true;
        m_lyric_path_not_exit = true;
    }

    //初始化歌曲列表控件
    //设置各列的宽度
    CRect rect;
    m_song_list_ctrl.GetWindowRect(rect);
    int width0, width1, width2, width3, width4;
    width0 = rect.Width() / 10;
    width1 = rect.Width() * 2 / 10;
    width2 = rect.Width() * 2 / 10;
    width3 = rect.Width() * 3 / 10;
    width4 = rect.Width() - width0 - width1 - width2 - width3 - theApp.DPI(20) - 1;
    //插入列
    m_song_list_ctrl.SetExtendedStyle(m_song_list_ctrl.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_LABELTIP);
    m_song_list_ctrl.InsertColumn(0, theApp.m_str_table.LoadText(L"TXT_SERIAL_NUMBER").c_str(), LVCFMT_LEFT, width0);		//插入第1列
    m_song_list_ctrl.InsertColumn(1, theApp.m_str_table.LoadText(L"TXT_TITLE").c_str(), LVCFMT_LEFT, width1);		//插入第2列
    m_song_list_ctrl.InsertColumn(2, theApp.m_str_table.LoadText(L"TXT_ARTIST").c_str(), LVCFMT_LEFT, width2);		//插入第3列
    m_song_list_ctrl.InsertColumn(3, theApp.m_str_table.LoadText(L"TXT_FILE_NAME").c_str(), LVCFMT_LEFT, width3);		//插入第3列
    m_song_list_ctrl.InsertColumn(4, theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_STATUS").c_str(), LVCFMT_LEFT, width4);		//插入第4列
    //插入项目
    for (size_t i{}; i < m_playlist.size(); i++)
    {
        CString tmp;
        tmp.Format(_T("%d"), i + 1);
        m_song_list_ctrl.InsertItem(i, tmp);
        m_song_list_ctrl.SetItemText(i, 1, m_playlist[i].GetTitle().c_str());
        m_song_list_ctrl.SetItemText(i, 2, m_playlist[i].GetArtist().c_str());
        m_song_list_ctrl.SetItemText(i, 3, m_playlist[i].GetFileName().c_str());
    }

    m_progress_bar.SetBackgroundColor(GetSysColor(COLOR_BTNFACE));
    m_progress_bar.ShowWindow(SW_HIDE);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void CLyricBatchDownloadDlg::OnBnClickedStartDownload()
{
    if (m_thread_info || m_playlist.empty())
        return;
    // TODO: 在此添加控件通知处理程序代码
    m_progress_bar.ShowWindow(SW_SHOW);

    //先清除“状态”一列的内容
    for (size_t i{}; i < m_playlist.size(); i++)
    {
        m_song_list_ctrl.SetItemText(i, 4, _T(""));
    }

    EnableControls(false);		//禁用控件

    m_thread_info = std::make_shared<ThreadInfo>();
    m_thread_info->hwnd = GetSafeHwnd();
    m_thread_info->download_translate = m_download_translate;
    m_thread_info->translation_on_same_line = theApp.m_general_setting_data.download_lyric_text_and_translation_in_same_line;
    m_thread_info->save_to_song_folder = m_save_to_song_folder;
    m_thread_info->skip_exist = m_skip_exist;
    m_thread_info->save_code = m_save_code;
    m_thread_info->multi_source = theApp.m_general_setting_data.lyric_download_service == GeneralSettingData::LDS_AUTO;
    m_thread_info->playlist = m_playlist;
    auto* task = new std::shared_ptr<ThreadInfo>(m_thread_info);
    if (AfxBeginThread(ThreadFunc, task) == nullptr)
    {
        delete task;
        m_thread_info.reset();
        EnableControls(true);
        m_info_static.SetWindowText(theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_STATUS_DOWNLOAD_FAILED").c_str());
    }
}


void CLyricBatchDownloadDlg::OnBnClickedSkipExistCheck()
{
    // TODO: 在此添加控件通知处理程序代码
    m_skip_exist = (m_skip_exist_check.GetCheck() != 0);
}


void CLyricBatchDownloadDlg::OnDestroy()
{
    if (m_thread_info)
        m_thread_info->canceled.store(true);
    CBaseDialog::OnDestroy();

    // TODO: 在此处添加消息处理程序代码
    SaveConfig();

}


void CLyricBatchDownloadDlg::OnCbnSelchangeCombo1()
{
    // TODO: 在此添加控件通知处理程序代码
    //获取组合框中选中的编码格式
    switch (m_save_code_combo.GetCurSel())
    {
    case 1: m_save_code = CodeType::UTF8; break;
    default: m_save_code = CodeType::ANSI; break;
    }
}


void CLyricBatchDownloadDlg::OnBnClickedDownloadTrasnlateCheck2()
{
    // TODO: 在此添加控件通知处理程序代码
    m_download_translate = (m_download_translate_chk.GetCheck() != 0);
}

//工作线程函数
UINT CLyricBatchDownloadDlg::ThreadFunc(LPVOID lpParam)
{
    CCommon::SetThreadLanguageList(theApp.m_str_table.GetLanguageTag());
    std::unique_ptr<std::shared_ptr<ThreadInfo>> task(static_cast<std::shared_ptr<ThreadInfo>*>(lpParam));
    const auto& pInfo = *task;
    const auto canceled = [&] { return pInfo->canceled.load(); };
    const auto report = [&](int row, const wchar_t* text) {
        if (canceled())
            return;
        {
            std::lock_guard<std::mutex> lock(pInfo->progress_mutex);
            pInfo->progress.emplace_back(row, text);
        }
        ::PostMessage(pInfo->hwnd, WM_BATCH_DOWNLOAD_PROGRESS, reinterpret_cast<WPARAM>(pInfo.get()), 0);
    };

    for (int i = 0; i < static_cast<int>(pInfo->playlist.size()); ++i)
    {
        if (canceled())
            return 0;
        report(i, nullptr);

        //设置要保存的歌词的路径
        wstring file_name;
        wstring dir;
        const SongInfo& cur_song{ pInfo->playlist[i] };
        bool save_to_lyric_folder = (!pInfo->save_to_song_folder && CCommon::FolderExist(theApp.m_lyric_setting_data.AbsoluteLyricPath()));	//是否保存到歌曲所在文件夹
        //保存到歌词文件
        if (cur_song.is_cue || COSUPlayerHelper::IsOsuFile(cur_song.file_path) || save_to_lyric_folder)
        {
            file_name = CSongInfoHelper::GetDisplayStr(cur_song, DF_ARTIST_TITLE);
            CCommon::FileNameNormalize(file_name);
            dir = theApp.m_lyric_setting_data.AbsoluteLyricPath();
        }
        //保存到歌曲所在目录
        else
        {
            file_name = CFilePathHelper(cur_song.GetFileName()).ReplaceFileExtension(nullptr);
            dir = CFilePathHelper(cur_song.file_path).GetDir();
        }
        //歌词保存路径
        wstring lyric_path = pInfo->multi_source ? AutoLyricDownload::OutputPath(cur_song, pInfo->save_to_song_folder) :
            dir + file_name + L".lrc";

        //判断歌词是否已经存在
        bool lyric_exist = CCommon::FileExist(lyric_path) || (!cur_song.lyric_file.empty());
        if (pInfo->skip_exist && lyric_exist)                   //如果设置了跳过已存在歌词的曲目，并且歌词已经存在，则跳过它
        {
            report(i, L"TXT_LYRIC_BDL_STATUS_SKIPPED");
            continue;
        }

        if (pInfo->multi_source)
        {
            wstring lyrics;
            const auto result = AutoLyricDownload::Find(cur_song, pInfo->download_translate,
                pInfo->translation_on_same_line, lyrics, canceled);
            if (canceled())
                return 0;
            if (result != DR_SUCCESS)
            {
                report(i, result == DR_NETWORK_ERROR ? L"TXT_LYRIC_BDL_STATUS_NETWORK_FAILED" :
                    L"TXT_LYRIC_BDL_STATUS_NO_MATCHED_LYRIC");
                continue;
            }
            bool char_cannot_convert{};
            const bool saved = pInfo->skip_exist ?
                AutoLyricDownload::SaveNewFile(lyric_path, lyrics, pInfo->save_code, &char_cannot_convert) :
                SaveLyric(lyric_path.c_str(), lyrics, pInfo->save_code, &char_cannot_convert);
            if (!saved)
            {
                report(i, pInfo->skip_exist && CCommon::FileExist(lyric_path) ?
                    L"TXT_LYRIC_BDL_STATUS_SKIPPED" : L"TXT_LYRIC_BDL_STATUS_FILE_WRITE_FAILED");
                continue;
            }
            auto saved_song = CSongDataManager::GetInstance().GetSongInfo3(cur_song);
            saved_song.lyric_file = lyric_path;
            saved_song.SetNoOnlineLyric(false);
            CSongDataManager::GetInstance().AddItem(saved_song);
            report(i, char_cannot_convert ? L"TXT_LYRIC_BDL_STATUS_ENCODE_WARNING" : L"TXT_LYRIC_BDL_STATUS_SUCCEEDED");
            continue;
        }

        //设置搜索关键字
        wstring search_result;      //查找歌曲返回的结果
        wstring lyric_str;          //下载好的歌词
        wstring keyword;            //查找的关键字
        if (cur_song.IsTitleEmpty())      //如果没有标题信息，就把文件名设为搜索关键字
        {
            keyword = cur_song.GetFileName();
            size_t index = keyword.rfind(L'.');         //查找最后一个点
            keyword = keyword.substr(0, index);         //去掉扩展名
        }
        else if (cur_song.IsArtistEmpty())	//如果有标题信息但是没有艺术家信息，就把标题设为搜索关键字
        {
            keyword = cur_song.title;
        }
        else		//否则将“艺术家 标题”设为搜索关键字
        {
            keyword = cur_song.artist + L' ' + cur_song.title;
        }

        //搜索歌曲
        wstring keyword_url = CInternetCommon::URLEncode(keyword);      //将搜索关键字转换成URL编码
        CString url = theApp.GetLyricDownload()->GetSearchUrl(keyword_url).c_str();
        int rtn = theApp.GetLyricDownload()->RequestSearch(wstring(url), search_result);       //发送歌曲搜索的网络请求
        if (canceled())        //由于CLyricDownloadCommon::HttpPost函数执行的时间比较长，所有在这里执行判断是否退出线程的处理
            return 0;
        if (rtn != 0)
        {
            report(i, L"TXT_LYRIC_BDL_STATUS_NETWORK_FAILED");
            continue;
        }

        //处理返回结果
        SongInfo song_info_ori{ CSongDataManager::GetInstance().GetSongInfo3(cur_song) };
        vector<CLyricDownloadCommon::ItemInfo> down_list;
        theApp.GetLyricDownload()->DisposeSearchResult(down_list, search_result);		//处理返回的查找结果，并将结果保存在down_list容器里
        if (down_list.empty())
        {
            report(i, L"TXT_LYRIC_BDL_STATUS_CANNOT_FIND_THIS_SONG");
            song_info_ori.SetNoOnlineLyric(true);
            CSongDataManager::GetInstance().AddItem(song_info_ori);
            continue;
        }

        //计算最佳选择项
        wstring title = cur_song.title;
        wstring artist = cur_song.artist;
        wstring album = cur_song.album;
        if (theApp.m_str_table.LoadText(L"TXT_EMPTY_TITLE") == title) title.clear();
        if (theApp.m_str_table.LoadText(L"TXT_EMPTY_ARTIST") == artist) artist.clear();
        if (theApp.m_str_table.LoadText(L"TXT_EMPTY_ALBUM") == album) album.clear();
        int best_matched = CLyricDownloadCommon::SelectMatchedItem(down_list, title, artist, album, cur_song.GetFileName(), true);
        if (best_matched < 0)
        {
            song_info_ori.SetNoOnlineLyric(true);
            CSongDataManager::GetInstance().AddItem(song_info_ori);
            report(i, L"TXT_LYRIC_BDL_STATUS_NO_MATCHED_LYRIC");
            continue;
        }

        //下载歌词
        theApp.GetLyricDownload()->DownloadLyric(down_list[best_matched].id, lyric_str, pInfo->download_translate);
        if (canceled())
            return 0;
        if (lyric_str.empty())
        {
            report(i, L"TXT_LYRIC_BDL_STATUS_DOWNLOAD_FAILED");
            continue;
        }

        //处理歌词文本
        if (!theApp.GetLyricDownload()->DisposeLryic(lyric_str, pInfo->download_translate))
        {
            report(i, L"TXT_LYRIC_BDL_STATUS_SONG_NO_LYRIC");
            continue;
        }

        song_info_ori.SetSongId(down_list[best_matched].id);
        CSongDataManager::GetInstance().AddItem(song_info_ori);

        //在歌词前面添加标签
        CLyricDownloadCommon::AddLyricTag(lyric_str, down_list[best_matched].id, down_list[best_matched].title, down_list[best_matched].artist, down_list[best_matched].album);

        //保存歌词
        bool char_cannot_convert;
        if (CLyricBatchDownloadDlg::SaveLyric(lyric_path.c_str(), lyric_str, pInfo->save_code, &char_cannot_convert))
        {
            if (char_cannot_convert)
                report(i, L"TXT_LYRIC_BDL_STATUS_ENCODE_WARNING");    //char_cannot_convert为true，则说明有无法转换的Unicode字符
            else
                report(i, L"TXT_LYRIC_BDL_STATUS_SUCCEEDED");
        }
        else
        {
            report(i, L"TXT_LYRIC_BDL_STATUS_FILE_WRITE_FAILED");
            continue;
        }

        if (pInfo->download_translate)
        {
            auto lyric_type = CLyrics::LyricType::LY_LRC;
            if (theApp.m_general_setting_data.lyric_download_service == GeneralSettingData::LDS_NETEASE)
                lyric_type = CLyrics::LyricType::LY_LRC_NETEASE;
            CLyrics lyrics{ lyric_path, lyric_type };		//打开保存过的歌词
            lyrics.SaveLyric2(theApp.m_general_setting_data.download_lyric_text_and_translation_in_same_line);
        }

    }
    if (!canceled())
        ::PostMessage(pInfo->hwnd, WM_BATCH_DOWNLOAD_COMPLATE, reinterpret_cast<WPARAM>(pInfo.get()), 0);
    return 0;
}


afx_msg LRESULT CLyricBatchDownloadDlg::OnBatchDownloadProgress(WPARAM wParam, LPARAM lParam)
{
    if (!m_thread_info || wParam != reinterpret_cast<WPARAM>(m_thread_info.get()))
        return 0;
    std::vector<std::pair<int, const wchar_t*>> updates;
    {
        std::lock_guard<std::mutex> lock(m_thread_info->progress_mutex);
        updates.swap(m_thread_info->progress);
    }
    for (const auto& [row, text] : updates)
    {
        if (text != nullptr)
        {
            m_song_list_ctrl.SetItemText(row, 4, theApp.m_str_table.LoadText(text).c_str());
            continue;
        }
        const int percent = static_cast<int>(static_cast<size_t>(row) * 100 / m_playlist.size());
        m_info_static.SetWindowText(theApp.m_str_table.LoadTextFormat(L"TXT_LYRIC_BDL_INFO_DOWNLOADING_INFO", { percent }).c_str());
        m_progress_bar.SetProgress(percent);
        m_song_list_ctrl.SetItemText(row, 4, theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_STATUS_DOWNLOADING").c_str());
        m_song_list_ctrl.EnsureVisible(row, FALSE);
    }
    return 0;
}

afx_msg LRESULT CLyricBatchDownloadDlg::OnBatchDownloadComplate(WPARAM wParam, LPARAM lParam)
{
    if (!m_thread_info || wParam != reinterpret_cast<WPARAM>(m_thread_info.get()))
        return 0;
    OnBatchDownloadProgress(wParam, lParam);
    const bool multi_source = m_thread_info->multi_source;
    m_thread_info.reset();
    SetDlgItemText(IDC_INFO_STATIC, theApp.m_str_table.LoadText(L"TXT_LYRIC_BDL_INFO_COMPLETE").c_str());
    //下载完成后重新载入歌词
    CPlayer::GetInstance().SearchLyrics(!multi_source);
    CPlayer::GetInstance().IniLyrics();
    EnableControls(true);		//启用控件
    m_progress_bar.SetProgress(100);
    return 0;
}


void CLyricBatchDownloadDlg::OnClose()
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值

    CBaseDialog::OnClose();
}


void CLyricBatchDownloadDlg::OnCancel()
{
    DestroyWindow();
}

void CLyricBatchDownloadDlg::OnOK()
{
    OnCancel();
}

void CLyricBatchDownloadDlg::OnBnClickedSaveToSongFolder()
{
    // TODO: 在此添加控件通知处理程序代码
    m_save_to_song_folder = true;
}


void CLyricBatchDownloadDlg::OnBnClickedSaveToLyricFolder()
{
    // TODO: 在此添加控件通知处理程序代码
    m_save_to_song_folder = false;
}
