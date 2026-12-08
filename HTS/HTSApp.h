#pragma once

#ifndef __AFXWIN_H__
    #error "PCH에 대해 이 파일을 포함하기 전에 'pch.h'를 포함합니다."
#endif

#include "Resource.h"

// ============================================================================
// HTSApp.h
// MFC CWinAppEx 기반 HTS 애플리케이션 진입점 클래스입니다.
// ============================================================================
class CHTSApp : public CWinAppEx
{
public:
    CHTSApp() noexcept = default;

    virtual BOOL InitInstance() override;
    virtual int ExitInstance() override;

    DECLARE_MESSAGE_MAP()
};

extern CHTSApp theApp;
