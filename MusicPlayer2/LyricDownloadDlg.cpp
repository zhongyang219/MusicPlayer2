// LyricDownloadDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "MusicPlayer2.h"
#include "Player.h"
#include "LyricDownloadDlg.h"
#include "MessageDlg.h"
#include "SongInfoHelper.h"
#include "SongDataManager.h"
#include "FilterHelper.h"
#include "IniHelper.h"
#include "AutoLyricDownload.h"


// CLyricDownloadDlg 对话框

IMPLEMENT_DYNAMIC(CLyricDownloadDlg, CBaseDialog)

CLyricDownloadDlg::CLyricDownloadDlg(CWnd* pParent /*=NULL*/)
	: CBaseDialog(IDD_LYRIC_DOWNLOAD_DIALOG, pParent),
      m_multi_source(theApp.m_general_setting_data.lyric_download_service == GeneralSettingData::LDS_AUTO)
{

}

CLyricDownloadDlg::~CLyricDownloadDlg()
{
}


void CLyricDownloadDlg::ShowDownloadList()
{
	m_down_list_ctrl.DeleteAllItems();
	for (size_t i{}; i < m_down_list.size(); i++)
	{
		CString tmp;
		tmp.Format(_T("%d"), i + 1);
		m_down_list_ctrl.InsertItem(i, tmp);
		m_down_list_ctrl.SetItemText(i, 1, m_down_list[i].title.c_str());
		m_down_list_ctrl.SetItemText(i, 2, m_down_list[i].artist.c_str());
		m_down_list_ctrl.SetItemText(i, 3, m_down_list[i].album.c_str());
		m_down_list_ctrl.SetItemText(i, 4, CPlayTime(m_down_list[i].duration).toString().c_str());
        if (m_multi_source)
            m_down_list_ctrl.SetItemText(i, 5, AutoLyricDownload::SourceName(m_down_list[i].source));
	}
}

bool CLyricDownloadDlg::SaveLyric(const wchar_t * path, CodeType code_type)
{
	bool char_connot_convert;
	string lyric_str = CCommon::UnicodeToStr(m_lyric_str, code_type, &char_connot_convert);
	if (char_connot_convert)	//当文件中包含Unicode字符时，询问用户是否要选择一个Unicode编码格式再保存
	{
        const wstring& info = theApp.m_str_table.LoadText(L"MSG_UNICODE_WARNING"); // 从string table载入字符串
        if (MessageBox(info.c_str(), NULL, MB_OKCANCEL | MB_ICONWARNING) != IDOK)
            return false;        // 如果用户点击了取消按钮，则返回false
	}

	ofstream out_put{ path, std::ios::binary };
    out_put << lyric_str;
    out_put.close();
    if (out_put.fail())
    {
        const wstring& info = theApp.m_str_table.LoadText(L"MSG_LYRIC_SAVE_FAILED");
        MessageBox(info.c_str(), NULL, MB_ICONWARNING | MB_OK);
        return false;
	}
	return true;
}

void CLyricDownloadDlg::SetID(wstring id)
{
    m_song.SetSongId(id);
    CSongDataManager::GetInstance().SetSongID(m_song, id);
}

void CLyricDownloadDlg::SaveConfig() const
{
	CIniHelper ini(theApp.m_config_path);
	ini.WriteBool(L"lyric_download", L"download_translate", m_download_translate);
	ini.WriteInt(L"lyric_download", L"save_as_utf8", static_cast<int>(m_save_code));
	ini.WriteBool(L"lyric_download", L"save_to_song_folder", m_save_to_song_folder);
	ini.WriteInt(L"lyric_download", L"search_max_item", m_search_max_item);
	ini.Save();
}

void CLyricDownloadDlg::LoadConfig()
{
	CIniHelper ini(theApp.m_config_path);
	m_download_translate = ini.GetBool(L"lyric_download", L"download_translate", true);
	m_save_code = static_cast<CodeType>(ini.GetInt(L"lyric_download", L"save_as_utf8", 1));
	m_save_to_song_folder = ini.GetBool(L"lyric_download", L"save_to_song_folder", true);
	m_search_max_item = ini.GetInt(L"lyric_download", L"search_max_item", 30);
}

wstring CLyricDownloadDlg::GetLyricFileName()
{
	std::wstring lyric_name;
	bool save_to_lyric_folder = (!m_save_to_song_folder && CCommon::FolderExist(theApp.m_lyric_setting_data.AbsoluteLyricPath()));	//是否保存到歌曲所在文件夹
	//cur、osu，或保存到歌词文件夹时，使用“艺术家-标题”格式命名
	if (m_song.is_cue || CPlayer::GetInstance().IsOsuFile() || save_to_lyric_folder)
	{
		lyric_name = CSongInfoHelper::GetDisplayStr(m_song, DF_ARTIST_TITLE);
		CCommon::FileNameNormalize(lyric_name);
	}
	else
	{
		lyric_name = m_song.GetFileName();
		lyric_name = CFilePathHelper(lyric_name).ReplaceFileExtension(nullptr);	//清除文件名的扩展名
	}
	return lyric_name;
}

wstring CLyricDownloadDlg::GetSavedDir() const
{
	bool save_to_lyric_folder = (!m_save_to_song_folder && CCommon::FolderExist(theApp.m_lyric_setting_data.AbsoluteLyricPath()));	//是否保存到歌曲所在文件夹
	if (save_to_lyric_folder)
		return theApp.m_lyric_setting_data.AbsoluteLyricPath();
	else
		return CFilePathHelper(m_song.file_path).GetDir();
}

wstring CLyricDownloadDlg::GetSavedPath()
{
    return GetSavedDir() + GetLyricFileName() + L".lrc";
}

CString CLyricDownloadDlg::GetDialogName() const
{
    return _T("LyricDownloadDlg");
}

bool CLyricDownloadDlg::InitializeControls()
{
    wstring temp;
    if (m_multi_source)
        temp = theApp.m_str_table.LoadText(L"TITLE_LYRIC_DL_AUTO");
    else if (theApp.m_general_setting_data.lyric_download_service == GeneralSettingData::LDS_QQMUSIC)
		temp = theApp.m_str_table.LoadText(L"TITLE_LYRIC_DL_QQMUSIC");
	else
		temp = theApp.m_str_table.LoadText(L"TITLE_LYRIC_DL");
    SetWindowTextW(temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_TITLE");
    SetDlgItemTextW(IDC_TXT_LYRIC_DL_TITLE_STATIC, temp.c_str());
    // IDC_TITLE_EDIT1
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_SEARCH");
    SetDlgItemTextW(IDC_SEARCH_BUTTON2, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_ARTIST");
    SetDlgItemTextW(IDC_TXT_LYRIC_DL_ARTIST_STATIC, temp.c_str());
    // IDC_ARTIST_EDIT1
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_INFO");
    SetDlgItemTextW(IDC_STATIC_INFO, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_UNLINK");
    SetDlgItemTextW(IDC_UNASSOCIATE_LINK, temp.c_str());
    // IDC_LYRIC_DOWN_LIST1
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_OPT");
    SetDlgItemTextW(IDC_TXT_LYRIC_DL_OPT_STATIC, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_WITH_TRANSLATION");
    SetDlgItemTextW(IDC_DOWNLOAD_TRANSLATE_CHECK1, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_SAVE_ENCODE_SEL");
    SetDlgItemTextW(IDC_TXT_LYRIC_DL_SAVE_ENCODE_SEL_STATIC, temp.c_str());
    // IDC_COMBO2
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_SAVE_DIR_SEL");
    SetDlgItemTextW(IDC_TXT_LYRIC_DL_SAVE_DIR_SEL_STATIC, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_SAVE_DIR_LYRIC");
    SetDlgItemTextW(IDC_SAVE_TO_LYRIC_FOLDER1, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_SAVE_DIR_SONG");
    SetDlgItemTextW(IDC_SAVE_TO_SONG_FOLDER1, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_SEL_DL");
    SetDlgItemTextW(IDC_DOWNLOAD_SELECTED, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_SEL_SAVE_AS");
    SetDlgItemTextW(IDC_SELECTED_SAVE_AS, temp.c_str());
    temp = theApp.m_str_table.LoadText(L"TXT_CLOSE");
    SetDlgItemTextW(IDCANCEL, temp.c_str());

    RepositionTextBasedControls({
        { CtrlTextInfo::L1, IDC_TXT_LYRIC_DL_TITLE_STATIC },
        { CtrlTextInfo::C0, IDC_TITLE_EDIT1 },
        { CtrlTextInfo::R1, IDC_SEARCH_BUTTON2, CtrlTextInfo::W32 },
        { CtrlTextInfo::L1, IDC_TXT_LYRIC_DL_ARTIST_STATIC },
        { CtrlTextInfo::C0, IDC_ARTIST_EDIT1 }
        }, CtrlTextInfo::W64);
    RepositionTextBasedControls({
        { CtrlTextInfo::R1, IDC_DOWNLOAD_SELECTED, CtrlTextInfo::W32 },
        { CtrlTextInfo::R2, IDC_SELECTED_SAVE_AS, CtrlTextInfo::W32 },
        { CtrlTextInfo::R3, IDCANCEL, CtrlTextInfo::W32 }
        });
    return true;
}

void CLyricDownloadDlg::DoDataExchange(CDataExchange* pDX)
{
	CBaseDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LYRIC_DOWN_LIST1, m_down_list_ctrl);
	DDX_Control(pDX, IDC_DOWNLOAD_TRANSLATE_CHECK1, m_download_translate_chk);
	DDX_Control(pDX, IDC_COMBO2, m_save_code_combo);
	DDX_Control(pDX, IDC_UNASSOCIATE_LINK, m_unassciate_lnk);
}


BEGIN_MESSAGE_MAP(CLyricDownloadDlg, CBaseDialog)
	ON_BN_CLICKED(IDC_SEARCH_BUTTON2, &CLyricDownloadDlg::OnBnClickedSearchButton2)
	ON_EN_CHANGE(IDC_TITLE_EDIT1, &CLyricDownloadDlg::OnEnChangeTitleEdit1)
	ON_EN_CHANGE(IDC_ARTIST_EDIT1, &CLyricDownloadDlg::OnEnChangeArtistEdit1)
	ON_NOTIFY(NM_CLICK, IDC_LYRIC_DOWN_LIST1, &CLyricDownloadDlg::OnNMClickLyricDownList1)
	ON_NOTIFY(NM_RCLICK, IDC_LYRIC_DOWN_LIST1, &CLyricDownloadDlg::OnNMRClickLyricDownList1)
	ON_BN_CLICKED(IDC_DOWNLOAD_SELECTED, &CLyricDownloadDlg::OnBnClickedDownloadSelected)
	ON_BN_CLICKED(IDC_DOWNLOAD_TRANSLATE_CHECK1, &CLyricDownloadDlg::OnBnClickedDownloadTranslateCheck1)
	ON_WM_DESTROY()
	ON_MESSAGE(WM_SEARCH_COMPLATE, &CLyricDownloadDlg::OnSearchComplate)
	ON_MESSAGE(WM_DOWNLOAD_COMPLATE, &CLyricDownloadDlg::OnDownloadComplate)
	ON_BN_CLICKED(IDC_SAVE_TO_SONG_FOLDER1, &CLyricDownloadDlg::OnBnClickedSaveToSongFolder1)
	ON_BN_CLICKED(IDC_SAVE_TO_LYRIC_FOLDER1, &CLyricDownloadDlg::OnBnClickedSaveToLyricFolder1)
	ON_BN_CLICKED(IDC_SELECTED_SAVE_AS, &CLyricDownloadDlg::OnBnClickedSelectedSaveAs)
	ON_CBN_SELCHANGE(IDC_COMBO2, &CLyricDownloadDlg::OnCbnSelchangeCombo2)
	ON_COMMAND(ID_LD_LYRIC_DOWNLOAD, &CLyricDownloadDlg::OnLdLyricDownload)
	ON_COMMAND(ID_LD_LYRIC_SAVEAS, &CLyricDownloadDlg::OnLdLyricSaveas)
	ON_COMMAND(ID_LD_COPY_TITLE, &CLyricDownloadDlg::OnLdCopyTitle)
	ON_COMMAND(ID_LD_COPY_ARTIST, &CLyricDownloadDlg::OnLdCopyArtist)
	ON_COMMAND(ID_LD_COPY_ALBUM, &CLyricDownloadDlg::OnLdCopyAlbum)
	ON_COMMAND(ID_LD_COPY_ID, &CLyricDownloadDlg::OnLdCopyId)
	ON_COMMAND(ID_LD_VIEW_ONLINE, &CLyricDownloadDlg::OnLdViewOnline)
	ON_NOTIFY(NM_DBLCLK, IDC_LYRIC_DOWN_LIST1, &CLyricDownloadDlg::OnNMDblclkLyricDownList1)
	ON_NOTIFY(NM_CLICK, IDC_UNASSOCIATE_LINK, &CLyricDownloadDlg::OnNMClickUnassociateLink)
	ON_COMMAND(ID_LD_PREVIEW, &CLyricDownloadDlg::OnLdPreview)
    ON_COMMAND(ID_LD_RELATE, &CLyricDownloadDlg::OnLdRelate)
END_MESSAGE_MAP()


// CLyricDownloadDlg 消息处理程序


bool CLyricDownloadDlg::IsItemSelectedValid() const
{
	return (m_item_selected >= 0 && m_item_selected < static_cast<int>(m_down_list.size()));
}

BOOL CLyricDownloadDlg::OnInitDialog()
{
	CBaseDialog::OnInitDialog();

	// TODO:  在此添加额外的初始化
	LoadConfig();

    SetIcon(IconMgr::IconType::IT_Download, FALSE);
    SetButtonIcon(IDC_SEARCH_BUTTON2, IconMgr::IconType::IT_Find);
    SetButtonIcon(IDC_DOWNLOAD_SELECTED, IconMgr::IconType::IT_Download);
    SetButtonIcon(IDC_SELECTED_SAVE_AS, IconMgr::IconType::IT_Save_As);

    m_song = CPlayer::GetInstance().GetCurrentSongInfo();

	if (m_song.IsTitleEmpty())		//如果没有标题信息，就把文件名设为标题
	{
        m_song.title = m_song.GetFileName();
		size_t index = m_song.title.rfind(L'.');
		m_song.title = m_song.title.substr(0, index);
	}
	if (m_song.IsArtistEmpty())	//没有艺术家信息，清空艺术家的文本
	{
		m_song.artist.clear();
	}
	if (m_song.IsAlbumEmpty())	//没有唱片集信息，清空唱片集的文本
	{
		m_song.album.clear();
	}

	SetDlgItemText(IDC_TITLE_EDIT1, m_song.title.c_str());
	SetDlgItemText(IDC_ARTIST_EDIT1, m_song.artist.c_str());

	//设置列表控件主题颜色
	//m_down_list_ctrl.SetColor(theApp.m_app_setting_data.theme_color);

	//初始化搜索结果列表控件
	CRect rect;
	m_down_list_ctrl.GetWindowRect(rect);
	int width0, width1, width2, width3, width4;
	width0 = rect.Width() / 10;
	width1 = rect.Width() * 3 / 10;
	width2 = rect.Width() * 2 / 10;
    width4 = rect.Width() / 10;
    const int source_width = m_multi_source ? rect.Width() * 17 / 100 : 0;
    width1 -= source_width / 3;
    width2 -= source_width / 3;
	width3 = rect.Width() - theApp.DPI(20) - 1 - width0 - width1 - width2 - width4 - source_width;

    m_down_list_ctrl.SetExtendedStyle(m_down_list_ctrl.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_LABELTIP);
	m_down_list_ctrl.InsertColumn(0, theApp.m_str_table.LoadText(L"TXT_SERIAL_NUMBER").c_str(), LVCFMT_LEFT, width0);
	m_down_list_ctrl.InsertColumn(1, theApp.m_str_table.LoadText(L"TXT_TITLE").c_str(), LVCFMT_LEFT, width1);
	m_down_list_ctrl.InsertColumn(2, theApp.m_str_table.LoadText(L"TXT_ARTIST").c_str(), LVCFMT_LEFT, width2);
	m_down_list_ctrl.InsertColumn(3, theApp.m_str_table.LoadText(L"TXT_ALBUM").c_str(), LVCFMT_LEFT, width3);
	m_down_list_ctrl.InsertColumn(4, theApp.m_str_table.LoadText(L"TXT_LENGTH").c_str(), LVCFMT_LEFT, width4);
    if (m_multi_source)
        m_down_list_ctrl.InsertColumn(5, theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_SOURCE").c_str(), LVCFMT_LEFT, source_width);

	//设置列表控件的提示总是置顶，用于解决如果弹出此窗口的父窗口具有置顶属性时，提示信息在窗口下面的问题
	m_down_list_ctrl.GetToolTips()->SetWindowPos(&CWnd::wndTopMost, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

	//m_tool_tip.Create(this, TTS_ALWAYSTIP);

	//初始化下载选项中控件的状态
	m_download_translate_chk.SetCheck(m_download_translate);
	m_save_code_combo.AddString(_T("ANSI"));
	m_save_code_combo.AddString(_T("UTF-8"));
	m_save_code_combo.SetCurSel(static_cast<int>(m_save_code));
	if (m_save_to_song_folder)
		((CButton*)GetDlgItem(IDC_SAVE_TO_SONG_FOLDER1))->SetCheck(TRUE);
	else
		((CButton*)GetDlgItem(IDC_SAVE_TO_LYRIC_FOLDER1))->SetCheck(TRUE);

	//判断歌词文件夹是否存在
	bool lyric_path_exist = CCommon::FolderExist(theApp.m_lyric_setting_data.AbsoluteLyricPath());
	if (!lyric_path_exist)		//如果歌词文件不存在，则禁用“保存到歌词文件夹”单选按钮，并强制选中“保存到歌曲所在目录”
	{
		((CButton*)GetDlgItem(IDC_SAVE_TO_LYRIC_FOLDER1))->EnableWindow(FALSE);
		((CButton*)GetDlgItem(IDC_SAVE_TO_LYRIC_FOLDER1))->SetCheck(FALSE);
		((CButton*)GetDlgItem(IDC_SAVE_TO_SONG_FOLDER1))->SetCheck(TRUE);
		m_save_to_song_folder = true;
	}

	m_unassciate_lnk.ShowWindow(SW_HIDE);

	return TRUE;  // return TRUE unless you set the focus to a control
				  // 异常: OCX 属性页应返回 FALSE
}


void CLyricDownloadDlg::OnBnClickedSearchButton2()
{
    if (m_search_thread_info || m_download_thread_info)
        return;
    SetDlgItemText(IDC_STATIC_INFO, theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_INFO_SEARCHING").c_str());
	GetDlgItem(IDC_SEARCH_BUTTON2)->EnableWindow(FALSE);		//点击“搜索”后禁用该按钮
    m_search_thread_info = std::make_shared<SearchThreadInfo>();
    m_search_thread_info->song = m_song;
    m_search_thread_info->multi_source = m_multi_source;
    m_search_thread_info->result_count = m_search_max_item;
    m_search_thread_info->hwnd = GetSafeHwnd();
    if (!m_multi_source)
    {
        const wstring keyword = CInternetCommon::URLEncode(m_song.artist + L' ' + m_song.title);
        m_search_thread_info->url = theApp.GetLyricDownload()->GetSearchUrl(keyword, m_search_max_item);
    }
    auto* task = new std::shared_ptr<SearchThreadInfo>(m_search_thread_info);
    if (AfxBeginThread(LyricSearchThreadFunc, task) == nullptr)
    {
        delete task;
        m_search_thread_info->rtn = CInternetCommon::FAILURE;
        OnSearchComplate(reinterpret_cast<WPARAM>(m_search_thread_info.get()), 0);
    }
}


void CLyricDownloadDlg::OnEnChangeTitleEdit1()
{
	// TODO:  如果该控件是 RICHEDIT 控件，它将不
	// 发送此通知，除非重写 CBaseDialog::OnInitDialog()
	// 函数并调用 CRichEditCtrl().SetEventMask()，
	// 同时将 ENM_CHANGE 标志“或”运算到掩码中。

	// TODO:  在此添加控件通知处理程序代码
	CString tmp;
	GetDlgItemText(IDC_TITLE_EDIT1, tmp);
	m_song.title = tmp;
}


void CLyricDownloadDlg::OnEnChangeArtistEdit1()
{
	// TODO:  如果该控件是 RICHEDIT 控件，它将不
	// 发送此通知，除非重写 CBaseDialog::OnInitDialog()
	// 函数并调用 CRichEditCtrl().SetEventMask()，
	// 同时将 ENM_CHANGE 标志“或”运算到掩码中。

	// TODO:  在此添加控件通知处理程序代码
	CString tmp;
	GetDlgItemText(IDC_ARTIST_EDIT1, tmp);
	m_song.artist = tmp;
}


void CLyricDownloadDlg::OnNMClickLyricDownList1(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
	// TODO: 在此添加控件通知处理程序代码
	m_item_selected = pNMItemActivate->iItem;
	*pResult = 0;
}


void CLyricDownloadDlg::OnNMRClickLyricDownList1(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
	// TODO: 在此添加控件通知处理程序代码
	m_item_selected = pNMItemActivate->iItem;

	if (IsItemSelectedValid())
	{
		//弹出右键菜单
        CMenu* pContextMenu = theApp.m_menu_mgr.GetMenu(MenuMgr::LdListMenu);
        pContextMenu->EnableMenuItem(ID_LD_RELATE, MF_BYCOMMAND | (m_multi_source ? MF_GRAYED : MF_ENABLED));
        m_down_list_ctrl.ShowPopupMenu(pContextMenu, pNMItemActivate->iItem, this);
    }

	*pResult = 0;
}


void CLyricDownloadDlg::OnBnClickedDownloadSelected()
{
    StartDownload(false);
}


void CLyricDownloadDlg::OnBnClickedSelectedSaveAs()
{
    StartDownload(true);
}

void CLyricDownloadDlg::StartDownload(bool save_as)
{
    if (!IsItemSelectedValid() || m_search_thread_info || m_download_thread_info)
        return;

    const auto& item = m_down_list[m_item_selected];
    if (!m_multi_source && !save_as)
        SetID(item.id);
    GetDlgItem(IDC_DOWNLOAD_SELECTED)->EnableWindow(FALSE);
    GetDlgItem(IDC_SELECTED_SAVE_AS)->EnableWindow(FALSE);
    GetDlgItem(IDC_SEARCH_BUTTON2)->EnableWindow(FALSE);
    m_download_thread_info = std::make_shared<DownloadThreadInfo>();
    m_download_thread_info->hwnd = GetSafeHwnd();
    m_download_thread_info->download_translate = m_download_translate;
    m_download_thread_info->translation_on_same_line = theApp.m_general_setting_data.download_lyric_text_and_translation_in_same_line;
    m_download_thread_info->save_as = save_as;
    m_download_thread_info->item = item;
    m_download_thread_info->multi_source = m_multi_source;
    auto* task = new std::shared_ptr<DownloadThreadInfo>(m_download_thread_info);
    if (AfxBeginThread(LyricDownloadThreadFunc, task) == nullptr)
    {
        delete task;
        m_download_thread_info->status = DR_NETWORK_ERROR;
        OnDownloadComplate(reinterpret_cast<WPARAM>(m_download_thread_info.get()), 0);
    }
}


void CLyricDownloadDlg::OnBnClickedDownloadTranslateCheck1()
{
	// TODO: 在此添加控件通知处理程序代码
	m_download_translate = (m_download_translate_chk.GetCheck() != 0);
}


void CLyricDownloadDlg::OnDestroy()
{
    if (m_search_thread_info)
        m_search_thread_info->canceled.store(true);
    if (m_download_thread_info)
        m_download_thread_info->canceled.store(true);
	CBaseDialog::OnDestroy();

	// TODO: 在此处添加消息处理程序代码
	SaveConfig();
}

UINT CLyricDownloadDlg::LyricSearchThreadFunc(LPVOID lpParam)
{
    CCommon::SetThreadLanguageList(theApp.m_str_table.GetLanguageTag());
    std::unique_ptr<std::shared_ptr<SearchThreadInfo>> task(static_cast<std::shared_ptr<SearchThreadInfo>*>(lpParam));
    const auto& info = *task;
    if (info->multi_source)
    {
        const bool ok = AutoLyricDownload::Search(info->song, info->items, info->result_count,
            [&] { return info->canceled.load(); });
        info->rtn = ok ? CInternetCommon::SUCCESS : CInternetCommon::FAILURE;
    }
    else
    {
        info->rtn = theApp.GetLyricDownload()->RequestSearch(info->url, info->result);
    }
    if (!info->canceled.load())
        ::PostMessage(info->hwnd, WM_SEARCH_COMPLATE, reinterpret_cast<WPARAM>(info.get()), 0);
    return 0;
}

UINT CLyricDownloadDlg::LyricDownloadThreadFunc(LPVOID lpParam)
{
    CCommon::SetThreadLanguageList(theApp.m_str_table.GetLanguageTag());
    std::unique_ptr<std::shared_ptr<DownloadThreadInfo>> task(static_cast<std::shared_ptr<DownloadThreadInfo>*>(lpParam));
    const auto& info = *task;
    if (info->multi_source)
    {
        info->status = AutoLyricDownload::Download(info->item, info->download_translate,
            info->translation_on_same_line, info->result);
    }
    else
    {
        const bool ok = theApp.GetLyricDownload()->DownloadLyric(info->item.id, info->result, info->download_translate);
        info->status = ok && !info->result.empty() ? DR_SUCCESS : DR_NETWORK_ERROR;
    }
    if (!info->canceled.load())
        ::PostMessage(info->hwnd, WM_DOWNLOAD_COMPLATE, reinterpret_cast<WPARAM>(info.get()), 0);
    return 0;
}


afx_msg LRESULT CLyricDownloadDlg::OnSearchComplate(WPARAM wParam, LPARAM lParam)
{
    if (!m_search_thread_info || wParam != reinterpret_cast<WPARAM>(m_search_thread_info.get()))
        return 0;
    const auto task = std::move(m_search_thread_info);
	//响应WM_SEARCH_CONPLATE消息
	GetDlgItem(IDC_SEARCH_BUTTON2)->EnableWindow(TRUE);	//搜索完成之后启用该按钮
	m_search_result = std::move(task->result);
    if(task->rtn != CInternetCommon::SUCCESS)
        SetDlgItemText(IDC_STATIC_INFO, theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_INFO").c_str());

    switch (task->rtn)
    {
    case CInternetCommon::FAILURE:
    {
        const wstring& info = theApp.m_str_table.LoadText(L"MSG_NETWORK_SEARCH_FAILED");
        MessageBox(info.c_str(), NULL, MB_ICONWARNING);
        return 0;
    }
    case CInternetCommon::OUTTIME:
    {
        const wstring& info = theApp.m_str_table.LoadText(L"MSG_NETWORK_SEARCH_TIME_OUT");
        MessageBox(info.c_str(), NULL, MB_ICONWARNING);
        return 0;
    }
    default: break;
    }
	//DEBUG模式下，将查找返回的结果保存到文件
#ifdef DEBUG
	ofstream out_put{ L".\\down.log", std::ios::binary };
	out_put << CCommon::UnicodeToStr(m_search_result, CodeType::UTF8);
#endif // DEBUG

    if (m_multi_source)
        m_down_list = std::move(task->items);
    else
        theApp.GetLyricDownload()->DisposeSearchResult(m_down_list, m_search_result);
	ShowDownloadList();			//将搜索的结果显示在列表控件中

	//计算搜索结果中最佳匹配项目
	int best_matched;
	bool id_releated{ false };
	std::wstring song_id;
    if (!m_multi_source)
    {
        CSongDataManager::GetInstance().GetSongID(m_song, song_id);
        m_song.SetSongId(song_id);
    }
    if (!song_id.empty())   //如果当前歌曲已经有关联的ID，则根据该ID在搜索结果列表中查找对应的项目
	{
		for (size_t i{}; i<m_down_list.size(); i++)
		{
            if (m_song.GetSongId() == m_down_list[i].id)
			{
				id_releated = true;
				best_matched = i;
				break;
			}
		}
	}
    if (m_multi_source)
        best_matched = AutoLyricDownload::BestMatch(task->song, m_down_list);
    else if (!id_releated)
		best_matched = CLyricDownloadCommon::SelectMatchedItem(m_down_list, m_song.title, m_song.artist, m_song.album, GetLyricFileName(), true);
    wstring info;
	m_unassciate_lnk.ShowWindow(SW_HIDE);
    SongInfo song_info_ori{ CSongDataManager::GetInstance().GetSongInfo3(m_song) };
	if (m_down_list.empty())
    {
        if (!m_multi_source)
        {
            song_info_ori.SetNoOnlineLyric(true);
            CSongDataManager::GetInstance().AddItem(song_info_ori);
        }
        info = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_INFO_SEARCH_NO_SONG");
    }
	else if (best_matched == -1)
    {
        if (!m_multi_source)
        {
            song_info_ori.SetNoOnlineLyric(true);
            CSongDataManager::GetInstance().AddItem(song_info_ori);
        }
        info = theApp.m_str_table.LoadText(L"TXT_LYRIC_DL_INFO_SEARCH_NO_MATCHED");
    }
	else if(id_releated)
	{
        info = theApp.m_str_table.LoadTextFormat(L"TXT_LYRIC_DL_INFO_SEARCH_RELATED", { best_matched + 1 });
		m_unassciate_lnk.ShowWindow(SW_SHOW);
	}
	else
        info = theApp.m_str_table.LoadTextFormat(L"TXT_LYRIC_DL_INFO_SEARCH_BEST_MATCHED", { best_matched + 1 });

    SetDlgItemText(IDC_STATIC_INFO, info.c_str());
	//自动选中列表中最佳匹配的项目
	m_down_list_ctrl.SetFocus();
    if (best_matched >= 0)
    {
        m_down_list_ctrl.SetItemState(best_matched, LVIS_FOCUSED | LVIS_SELECTED, LVIS_FOCUSED | LVIS_SELECTED);
        m_down_list_ctrl.EnsureVisible(best_matched, FALSE);
    }
	m_item_selected = best_matched;
	return 0;
}


afx_msg LRESULT CLyricDownloadDlg::OnDownloadComplate(WPARAM wParam, LPARAM lParam)
{
    if (!m_download_thread_info || wParam != reinterpret_cast<WPARAM>(m_download_thread_info.get()))
        return 0;
    const auto task = std::move(m_download_thread_info);
    m_lyric_str = std::move(task->result);
    GetDlgItem(IDC_SEARCH_BUTTON2)->EnableWindow(TRUE);
	GetDlgItem(IDC_DOWNLOAD_SELECTED)->EnableWindow(TRUE);		//下载完成后启用该按钮
	GetDlgItem(IDC_SELECTED_SAVE_AS)->EnableWindow(TRUE);		//下载完成后启用该按钮
	if (task->status == DR_NETWORK_ERROR)
	{
        const wstring& info = theApp.m_str_table.LoadText(L"MSG_NETWORK_LYRIC_DOWNLOAD_FAILED");
        MessageBox(info.c_str(), NULL, MB_ICONWARNING);
		return 0;
	}
	if (task->status != DR_SUCCESS ||
        (!m_multi_source && !theApp.GetLyricDownload()->DisposeLryic(m_lyric_str, task->download_translate)))
	{
        const wstring& info = theApp.m_str_table.LoadText(L"MSG_NETWORK_SONG_NO_LYRIC");
        MessageBox(info.c_str(), NULL, MB_ICONWARNING);
		return 0;
	}

    if (!m_multi_source)
    {
        const auto& item = task->item;
        CLyricDownloadCommon::AddLyricTag(m_lyric_str, item.id, item.title, item.artist, item.album);
    }

	//保存歌词
    if (!task->save_as)
	{
        if (!m_save_to_song_folder && !CCommon::FolderExist(theApp.m_lyric_setting_data.AbsoluteLyricPath()))
        {
            const wstring& info = theApp.m_str_table.LoadText(L"MSG_LYRIC_FOLDER_NOT_EXIST");
            MessageBox(info.c_str(), NULL, MB_ICONWARNING | MB_OK);
            return 0;
        }
        wstring saved_path = GetSavedPath();
		if (CCommon::FileExist(saved_path))
		{
            const wstring& info = theApp.m_str_table.LoadText(L"MSG_LYRIC_OVERWRITE_INQUIRY");
            if (MessageBox(info.c_str(), NULL, MB_ICONWARNING | MB_OKCANCEL) == IDCANCEL)
				return 0;
		}
		if (!SaveLyric(saved_path.c_str(), m_save_code))	//保存歌词
			return 0;
		if (!m_multi_source && task->download_translate)
		{
			auto lyric_type = CLyrics::LyricType::LY_LRC;
			if (theApp.m_general_setting_data.lyric_download_service == GeneralSettingData::LDS_NETEASE)
				lyric_type = CLyrics::LyricType::LY_LRC_NETEASE;
			CLyrics lyrics{ saved_path, lyric_type };		//打开保存过的歌词
			lyrics.SaveLyric2(theApp.m_general_setting_data.download_lyric_text_and_translation_in_same_line);
		}

        if (m_song == CPlayer::GetInstance().GetCurrentSongInfo())         //如果正在播放的歌曲还是当前下载歌词的歌曲，才更新歌词显示
			CPlayer::GetInstance().IniLyrics(saved_path);
        wstring info = theApp.m_str_table.LoadTextFormat(L"MSG_LYRIC_DOWNLOAD_COMPLETE_SAVED", { saved_path });
        MessageBox(info.c_str(), NULL, MB_ICONINFORMATION);
	}
	else
	{
		//设置过滤器
        wstring filter = FilterHelper::GetLyricFileFilter();
		//构造保存文件对话框
        CFileDialog fileDlg(FALSE, _T("lrc"), GetSavedPath().c_str(), OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, filter.c_str(), this);
		//为“另存为”对话框添加一个组合选择框
		fileDlg.AddComboBox(IDC_SAVE_COMBO_BOX);
		//为组合选择框添加项目
        fileDlg.AddControlItem(IDC_SAVE_COMBO_BOX, 0, theApp.m_str_table.LoadText(L"TXT_SAVE_AS_ANSI").c_str());
        fileDlg.AddControlItem(IDC_SAVE_COMBO_BOX, 1, theApp.m_str_table.LoadText(L"TXT_SAVE_AS_UTF8").c_str());
		//为组合选择框设置默认选中的项目
		fileDlg.SetSelectedControlItem(IDC_SAVE_COMBO_BOX, static_cast<int>(m_save_code));

		//显示保存文件对话框
		if (IDOK == fileDlg.DoModal())
		{
			DWORD selected_item;
			fileDlg.GetSelectedControlItem(IDC_SAVE_COMBO_BOX, selected_item);	//获取“编码格式”中选中的项目
			CodeType save_code{};
			switch (selected_item)
			{
			case 0: save_code = CodeType::ANSI; break;
			case 1: save_code = CodeType::UTF8; break;
			default: break;
			}
			wstring saved_path{ fileDlg.GetPathName().GetString() };
			if (!SaveLyric(saved_path.c_str(), save_code))	//保存歌词
				return 0;

			if (!m_multi_source && task->download_translate)
			{
				auto lyric_type = CLyrics::LyricType::LY_LRC;
				if (theApp.m_general_setting_data.lyric_download_service == GeneralSettingData::LDS_NETEASE)
					lyric_type = CLyrics::LyricType::LY_LRC_NETEASE;
				CLyrics lyrics{ saved_path, lyric_type };		//打开保存过的歌词
				lyrics.SaveLyric2(theApp.m_general_setting_data.download_lyric_text_and_translation_in_same_line);
			}

            if (m_song == CPlayer::GetInstance().GetCurrentSongInfo())      //如果正在播放的歌曲还是当前下载歌词的歌曲，才更新歌词显示
                CPlayer::GetInstance().IniLyrics(saved_path);
		}
	}
	return 0;
}


void CLyricDownloadDlg::OnBnClickedSaveToSongFolder1()
{
	// TODO: 在此添加控件通知处理程序代码
	m_save_to_song_folder = true;
}


void CLyricDownloadDlg::OnBnClickedSaveToLyricFolder1()
{
	// TODO: 在此添加控件通知处理程序代码
	m_save_to_song_folder = false;
}


void CLyricDownloadDlg::OnCbnSelchangeCombo2()
{
	// TODO: 在此添加控件通知处理程序代码
	//获取组合框中选中的编码格式
	switch (m_save_code_combo.GetCurSel())
	{
	case 1: m_save_code = CodeType::UTF8; break;
	default: m_save_code = CodeType::ANSI; break;
	}
}


void CLyricDownloadDlg::OnLdLyricDownload()
{
	// TODO: 在此添加命令处理程序代码
	OnBnClickedDownloadSelected();
}


void CLyricDownloadDlg::OnLdLyricSaveas()
{
	// TODO: 在此添加命令处理程序代码
	OnBnClickedSelectedSaveAs();
}


void CLyricDownloadDlg::OnLdCopyTitle()
{
	// TODO: 在此添加命令处理程序代码
	if (IsItemSelectedValid())
	{
		if(!CCommon::CopyStringToClipboard(m_down_list[m_item_selected].title))
            MessageBox(theApp.m_str_table.LoadText(L"MSG_COPY_CLIPBOARD_FAILED").c_str(), NULL, MB_ICONWARNING);
	}
}


void CLyricDownloadDlg::OnLdCopyArtist()
{
	// TODO: 在此添加命令处理程序代码
	if (IsItemSelectedValid())
	{
		if (!CCommon::CopyStringToClipboard(m_down_list[m_item_selected].artist))
            MessageBox(theApp.m_str_table.LoadText(L"MSG_COPY_CLIPBOARD_FAILED").c_str(), NULL, MB_ICONWARNING);
	}
}


void CLyricDownloadDlg::OnLdCopyAlbum()
{
	// TODO: 在此添加命令处理程序代码
	if (IsItemSelectedValid())
	{
		if (!CCommon::CopyStringToClipboard(m_down_list[m_item_selected].album))
            MessageBox(theApp.m_str_table.LoadText(L"MSG_COPY_CLIPBOARD_FAILED").c_str(), NULL, MB_ICONWARNING);
	}
}


void CLyricDownloadDlg::OnLdCopyId()
{
	// TODO: 在此添加命令处理程序代码
	if (IsItemSelectedValid())
	{
		if (!CCommon::CopyStringToClipboard(m_down_list[m_item_selected].id))
            MessageBox(theApp.m_str_table.LoadText(L"MSG_COPY_CLIPBOARD_FAILED").c_str(), NULL, MB_ICONWARNING);
	}
}


void CLyricDownloadDlg::OnLdViewOnline()
{
	// TODO: 在此添加命令处理程序代码
	if (IsItemSelectedValid())
	{
		//获取网易云音乐中该歌曲的在线接听网址

		const auto& item = m_down_list[m_item_selected];
        const wstring song_url = m_multi_source ? AutoLyricDownload::OnlineUrl(item) :
            theApp.GetLyricDownload()->GetOnlineUrl(item.id);
		//打开超链接
		ShellExecute(NULL, _T("open"), song_url.c_str(), NULL, NULL, SW_SHOW);
	}
}

//双击列表项目后下载选中项目
void CLyricDownloadDlg::OnNMDblclkLyricDownList1(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
	// TODO: 在此添加控件通知处理程序代码
	m_item_selected = pNMItemActivate->iItem;
	if (IsItemSelectedValid())
	{
		OnBnClickedDownloadSelected();
	}
	*pResult = 0;
}


BOOL CLyricDownloadDlg::PreTranslateMessage(MSG* pMsg)
{
	// TODO: 在此添加专用代码和/或调用基类
	//if (pMsg->message == WM_MOUSEMOVE)
	//	m_tool_tip.RelayEvent(pMsg);

	return CBaseDialog::PreTranslateMessage(pMsg);
}


void CLyricDownloadDlg::OnNMClickUnassociateLink(NMHDR *pNMHDR, LRESULT *pResult)
{
	// TODO: 在此添加控件通知处理程序代码
    SetID(wstring());
	m_unassciate_lnk.ShowWindow(SW_HIDE);

	*pResult = 0;
}


void CLyricDownloadDlg::OnLdPreview()
{
    if (!IsItemSelectedValid() || m_download_thread_info || m_search_thread_info)
        return;

    const auto& item = m_down_list[m_item_selected];
    wstring result;
    DownloadResult status = DR_SUCCESS;
    {
        CWaitCursor wait_cursor;
        if (m_multi_source)
        {
            status = AutoLyricDownload::Download(item, m_download_translate,
                theApp.m_general_setting_data.download_lyric_text_and_translation_in_same_line, result);
        }
        else if (!theApp.GetLyricDownload()->DownloadLyric(item.id, result, m_download_translate) || result.empty())
        {
            status = DR_NETWORK_ERROR;
        }
    }

    if (status == DR_NETWORK_ERROR)
    {
        const wstring& info = theApp.m_str_table.LoadText(L"MSG_NETWORK_LYRIC_DOWNLOAD_FAILED");
        MessageBox(info.c_str(), NULL, MB_ICONWARNING);
        return;
    }
    if (status != DR_SUCCESS ||
        (!m_multi_source && !theApp.GetLyricDownload()->DisposeLryic(result, m_download_translate)))
    {
        const wstring& info = theApp.m_str_table.LoadText(L"MSG_NETWORK_SONG_NO_LYRIC");
        MessageBox(info.c_str(), NULL, MB_ICONWARNING);
        return;
    }

    if (!m_multi_source)
    {
        CLyricDownloadCommon::AddLyricTag(result, item.id, item.title, item.artist, item.album);
        const auto lyric_type = theApp.m_general_setting_data.lyric_download_service == GeneralSettingData::LDS_NETEASE ?
            CLyrics::LyricType::LY_LRC_NETEASE : CLyrics::LyricType::LY_LRC;
        CLyrics lyrics;
        lyrics.LyricsFromRowString(result, lyric_type);
        result = lyrics.GetLyricsString2(theApp.m_general_setting_data.download_lyric_text_and_translation_in_same_line);
    }

    // 显示预览窗口
    CMessageDlg dlg(L"LrcPreviewDlg");
    dlg.SetWindowTitle(theApp.m_str_table.LoadText(L"TITLE_LYRIC_PREVIEW"));
    wstring info = item.artist + L" - " + item.title;
    dlg.SetInfoText(info);
    dlg.SetMessageText(result);
    dlg.DoModal();
}


void CLyricDownloadDlg::OnLdRelate()
{
    // TODO: 在此添加命令处理程序代码
    if (!m_multi_source && IsItemSelectedValid())
    {
        SetID(m_down_list[m_item_selected].id);     // 将选中项目的歌曲ID关联到歌曲
    }
}
