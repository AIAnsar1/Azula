#pragma once


#include <sys/types.h>
#include <libgen.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>

#include "kernel/azula_module.hh"


#define PORT_CVS 2401



struct AzulaCVSSessionData {
    char *szDir = nullptr;
};

enum class AzulaModuleState : std::int32_t {
    New = 0,
    Running = 1,
    Exiting = 2,
    Complete = 3
};

static int azula_try_login(int hSocket, AzulaSLogin** login, AzulaCVSSessionData* _psSessionData, char* szLogin, char* szPassword) noexcept;
static int azula_init_module(AzulaSLogin* login, AzulaCVSSessionData *_psSessionData) noexcept;

int azula_get_param_number() noexcept
{
    return 0;
}

void azula_summary_usage(char **ppszSummary) noexcept
{
    int  iLength = 0;

    if (*ppszSummary == nullptr)
    {
        iLength = static_cast<int>(strlen(MODULE_SUMMARY_USAGE) + strlen(MODULE_VERSION) + strlen(MODULE_SUMMARY_FORMAT) + 1);
        *ppszSummary = static_cast<char*>(malloc(static_cast<std::size_t>(iLength)));

        if (*ppszSummary == nullptr)
        {
            azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s reports an error in summaryUsage() : malloc failed", MODULE_NAME);
            return;
        }
        memset(*ppszSummary, 0, static_cast<std::size_t>(iLength));
        snprintf(*ppszSummary, static_cast<std::size_t>(iLength), MODULE_SUMMARY_FORMAT, MODULE_SUMMARY_USAGE, MODULE_VERSION);
    }
    else
    {
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s reports an error in summaryUsage() : ppszSummary must be NULL when called", MODULE_NAME);
    }
}


void azula_show_usage() noexcept
{
    azula_write_verbose(AZULA_VB_NONE, "[ ETA ]: %s (%s) %s :: %s\n", MODULE_NAME, MODULE_VERSION, MODULE_AUTHOR, MODULE_SUMMARY_USAGE);
    azula_write_verbose(AZULA_VB_NONE, "[ ETA ]: Available module options:");
    azula_write_verbose(AZULA_VB_NONE, "[ ETA ]:   DIR:? ");
    azula_write_verbose(AZULA_VB_NONE, "[ ETA ]:     Sets target directory name. If left unset, the default is \"/root\"");
    azula_write_verbose(AZULA_VB_NONE, "");
    azula_write_verbose(AZULA_VB_NONE, "[ ETA ]:   Usage example: \"-M cvs -m DIR:/some_project\"");
    azula_write_verbose(AZULA_VB_NONE, "");
}


int azula_go(AzulaSLogin* logins, int argc, char *argv[]) noexcept
{
    int i = 0;
    char *strtok_ptr = nullptr, *pOpt = nullptr, *pOptTmp = nullptr;
    AzulaCVSSessionData *psSessionData = nullptr;

    psSessionData = static_cast<AzulaCVSSessionData*>(malloc(sizeof(AzulaCVSSessionData)));
    if (psSessionData == nullptr)
    {
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s reports an error in go() : malloc failed", MODULE_NAME);
        return AzulaResult::Failure;
    }
    memset(psSessionData, 0, sizeof(AzulaCVSSessionData));

    if ((argc < 0) || (argc > 1))
    {
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s: Incorrect number of parameters passed to module (%d). Use \"-q\" option to display module usage.", MODULE_NAME, argc);
        AZULA_FREE(psSessionData);
        return AzulaResult::Failure;
    }
    else
    {
        azula_write_error(AZULA_ERR_DEBUG_MODULE, "[ ETA ]: OMG teh %s module has been called!!", MODULE_NAME);

        for (i=0; i<argc; i++) {
            pOptTmp = strdup(argv[i]);
            if (pOptTmp == nullptr)
            {
                azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s reports an error in go() : strdup failed", MODULE_NAME);
                AZULA_FREE(psSessionData); // Используем макрос FREE
                return AzulaResult::Failure; // Используем enum class
            }
            azula_write_error(AZULA_ERR_DEBUG_MODULE, "[ ETA ]: Processing complete option: %s", pOptTmp);
            pOpt = strtok_r(pOptTmp, ":", &strtok_ptr);
            azula_write_error(AZULA_ERR_DEBUG_MODULE, "[ ETA ]: Processing option: %s", pOpt);

            if (strcmp(pOpt, "DIR") == 0)
            {
                pOpt = strtok_r(nullptr, "\0", &strtok_ptr);
                azula_write_error(AZULA_ERR_DEBUG_MODULE, "[ ETA ]: Processing option parameter: %s", pOpt);

                if ( pOpt )
                {
                    psSessionData->szDir = strdup(pOpt);
                    if (psSessionData->szDir == nullptr)
                    {
                        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s reports an error in go() : strdup failed for szDir", MODULE_NAME);
                        free(pOptTmp);
                        AZULA_FREE(psSessionData);
                        return AzulaResult::Failure;
                    }
                }
                else
                    azula_write_error(AZULA_ERR_WARNING, "[ ETA ]: Method DIR requires value to be set.");
            }
            else
                azula_write_error(AZULA_ERR_WARNING, "[ ETA ]: Invalid method: %s.", pOpt);

            free(pOptTmp);
        }

        azula_init_module(logins, psSessionData);
    }

    if (psSessionData->szDir != nullptr) {
        free(psSessionData->szDir);
        psSessionData->szDir = nullptr;
    }
    AZULA_FREE(psSessionData);
    return AzulaResult::Success;
}

int initModule(AzulaSLogin* psLogin, AzulaCVSSessionData *_psSessionData) noexcept
{
    int hSocket = -1;
    AzulaModuleState nState = AzulaModuleState::New; // Используем enum class
    AzulaSCredentialSet *psCredSet = nullptr;
    AzulaSConnectParams params{};

    psCredSet = static_cast<AzulaSCredentialSet*>(malloc(sizeof(AzulaSCredentialSet)));
    if (psCredSet == nullptr) { // Проверка на неудачное выделение памяти
        azula_write_error(AZULA_ERR_ERROR, "[%s] Error in initModule() : malloc failed", MODULE_NAME);
        return AzulaResult::Failure; // Используем enum class
    }
    memset(psCredSet, 0, sizeof(AzulaSCredentialSet));

    if (azula_get_next_credSet(psLogin, psCredSet) == AzulaResult::Failure)
    {
        azula_write_error(AZULA_ERR_ERROR, "[%s] Error retrieving next credential set to test.", MODULE_NAME);
        nState = AzulaModuleState::Complete;
    }
    else if (psCredSet->psUser)
    {
        azula_write_error(AZULA_ERR_DEBUG_MODULE, "[%s] module started for host: %s user: %s", MODULE_NAME, psLogin->psServer->pHostIP, psCredSet->psUser->pUser);
    }
    else
    {
        azula_write_error(AZULA_ERR_DEBUG_MODULE, "[%s] module started for host: %s - no more available users to test.", MODULE_NAME);
        nState = AzulaModuleState::Complete;
    }

    memset(&params, 0, sizeof(AzulaSConnectParams));

    if (psLogin->psServer->psAudit->iPortOverride > 0)
        params.nPort = psLogin->psServer->psAudit->iPortOverride;
    else
        params.nPort = PORT_CVS;

    azula_init_connection_params(psLogin, &params);

    if (_psSessionData->szDir == nullptr)
    {
        _psSessionData->szDir = static_cast<char*>(malloc(6));
        if (_psSessionData->szDir == nullptr) { // Проверка на неудачное выделение памяти
            azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s Error in initModule() : malloc failed for szDir", MODULE_NAME);
            AZULA_FREE(psCredSet);
            return AzulaResult::Failure;
        }
        memset(_psSessionData->szDir, 0, 6);
        snprintf(_psSessionData->szDir, 6, "/root");
    }

    azula_write_error(AZULA_ERR_DEBUG_MODULE, "[ ETA ]: %s Set directory name: %s", MODULE_NAME, _psSessionData->szDir);

    while (nState != AzulaModuleState::Complete) // Используем enum class
    {
        switch(nState)
        {
            case AzulaModuleState::New:
                if (hSocket > 0)
                {
                    azula_disconnect(hSocket);
                }

                if (psLogin->psServer->psHost->iUseSSL > 0)
                    hSocket = azula_connect_SSL(&params);
                else
                    hSocket = azula_connect(&params);

                if (hSocket < 0)
                {
                    azula_write_error(AZULA_ERR_NOTICE, "[ ETA ]: %s: failed to connect, port %d was not open on %s", MODULE_NAME, params.nPort, psLogin->psServer->pHostIP);
                    psLogin->iResult = AzulaLoginResult::Unknown;
                    AZULA_FREE(psCredSet);
                    return AzulaResult::Failure;
                }

                azula_write_error(AZULA_ERR_DEBUG_MODULE, "Connected");
                nState = AzulaModuleState::Running;

                break;
            case AzulaModuleState::Running:
                nState = static_cast<AzulaModuleState>(azula_try_login(hSocket, &psLogin, _psSessionData, psCredSet->psUser->pUser, psCredSet->pPass)); // Используем enum class и static_cast

                if (psLogin->iResult != AzulaLoginResult::Unknown)
                {
                    if (azula_get_next_credSet(psLogin, psCredSet) == AzulaResult::Failure)
                    {
                        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s Error retrieving next credential set to test.", MODULE_NAME);
                        nState = AzulaModuleState::Exiting;
                    }
                    else
                    {
                        if (psCredSet->iStatus == AzulaCredentialStatus::Done)
                        {
                            azula_write_error(AZULA_ERR_DEBUG_MODULE, "[ ETA ]: %s No more available credential sets to test.", MODULE_NAME);
                            nState = AzulaModuleState::Exiting;
                        }
                        else if (psCredSet->iStatus == AzulaCredentialStatus::NewUser)
                        {
                            azula_write_error(AZULA_ERR_DEBUG_MODULE, "[ ETA ]: %s Starting testing for new user: %s.", MODULE_NAME, psCredSet->psUser->pUser);
                            nState = AzulaModuleState::New;
                        }
                        else
                        {
                            azula_write_error(AZULA_ERR_DEBUG_MODULE, "[ ETA ]: %s Next credential set - user: %s password: %s", MODULE_NAME, psCredSet->psUser->pUser, psCredSet->pPass);
                        }
                    }
                }
                break;
            case AzulaModuleState::Exiting:
                if (hSocket > 0)
                    azula_disconnect(hSocket);
                hSocket = -1;
                nState = AzulaModuleState::Complete;
                break;
            default:
                azula_write_error(AZULA_ERR_CRITICAL, "[ ETA ]: Unknown %s module state %d", MODULE_NAME, static_cast<int>(nState));
                if (hSocket > 0)
                    azula_disconnect(hSocket);
                hSocket = -1;
                psLogin->iResult = AzulaLoginResult::Unknown;
                AZULA_FREE(psCredSet);
                return AzulaResult::Failure;
        }
    }

    AZULA_FREE(psCredSet);
    return AzulaResult::Success;
}

/* Module Specific Functions */

int tryLogin(int hSocket, AzulaSLogin** psLogin, AzulaCVSSessionData* _psSessionData, char* szLogin, char* szPassword) noexcept
{
    int iRet = 0, nSendBufferSize = 0, nReceiveBufferSize = 0;
    unsigned int i = 0;
    unsigned char* bufReceive = nullptr;
    char *szAuth = nullptr, *szPassTmp = nullptr;

    /* evil cvs encryption sheme...
            0 111           P 125           p  58
    ! 120   1  52   A  57   Q  55   a 121   q 113
    "  53   2  75   B  83   R  54   b 117   r  32
            3 119   C  43   S  66   c 104   s  90
            4  49   D  46   T 124   d 101   t  44
    % 109   5  34   E 102   U 126   e 100   u  98
    &  72   6  82   F  40   V  59   f  69   v  60
    ' 108   7  81   G  89   W  47   g  73   w  51
    (  70   8  95   H  38   X  92   h  99   x  33
    )  64   9  65   I 103   Y  71   i  63   y  97
    *  76   : 112   J  45   Z 115   j  94   z  62
    +  67   ;  86   K  50           k  93
    , 116   < 118   L  42           l  39
    -  74   = 110   M 123           m  37
    .  68   > 122   N  91           n  61
    /  87   ? 105   O  35   _  56   o  48
    */

    char key[] = { 0, 120, 53, 0, 0, 109, 72, 108, 70, 64, 76, 67, 116, 74, 68, 87,
      111, 52, 75, 119, 49, 34, 82, 81, 95, 65, 112, 86, 118, 110, 122, 105,
      0, 57, 83, 43, 46, 102, 40, 89, 38, 103, 45, 50, 42, 123, 91, 35,
      125, 55, 54, 66, 124, 126, 59, 47, 92, 71, 115, 0, 0, 0, 0, 56,
      0, 121, 117, 104, 101, 100, 69, 73, 99, 63, 94, 93, 39, 37, 61, 48,
      58, 113, 32, 90, 44, 98, 60, 51, 33, 97, 62
    }; /* 92 characters */

    if (!psLogin || !*psLogin || !_psSessionData || !szLogin || !szPassword)
    {
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s Error in tryLogin() : nullptr parameter", MODULE_NAME);
        return static_cast<int>(AzulaModuleState::Exiting);
    }

    if (strlen(szPassword) > 92)
    {
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s Password must be limited to 92 or less characters.", MODULE_NAME);
        return static_cast<int>(AzulaModuleState::Exiting);
    }

    szPassTmp = strdup(szPassword);
    if (szPassTmp == nullptr)
    {
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s Error in tryLogin() : strdup failed for szPassTmp", MODULE_NAME);
        return static_cast<int>(AzulaModuleState::Exiting);
    }

    for (i = 0; i < strlen(szPassTmp); i++)
        szPassTmp[i] = key[static_cast<unsigned char>(szPassTmp[i]) - 0x20];

    nSendBufferSize = static_cast<int>(strlen(_psSessionData->szDir) + strlen(szLogin) + strlen(szPassTmp) + 56);
    szAuth = static_cast<char*>(malloc(static_cast<std::size_t>(nSendBufferSize) + 1));
    if (szAuth == nullptr)
    {
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s Error in tryLogin() : malloc failed for szAuth", MODULE_NAME);
        free(szPassTmp); // Освобождаем память, выделенную strdup
        return static_cast<int>(AzulaModuleState::Exiting);
    }
    memset(szAuth, 0, static_cast<std::size_t>(nSendBufferSize) + 1);
    snprintf(szAuth, static_cast<std::size_t>(nSendBufferSize) + 1, "BEGIN VERIFICATION REQUEST\n%s\n%s\nA%s\nEND VERIFICATION REQUEST\n", _psSessionData->szDir, szLogin, szPassTmp); // Используем snprintf вместо sprintf для безопасности

    if (azula_send(hSocket, reinterpret_cast<unsigned char*>(szAuth), nSendBufferSize, 0) < 0) // Используем reinterpret_cast
    {
        azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s failed: medusaSend was not successful", MODULE_NAME);
        free(szPassTmp);
        free(szAuth);
        return static_cast<int>(AzulaModuleState::Exiting);
    }

    nReceiveBufferSize = 0;
    bufReceive = azula_receive_raw(hSocket, &nReceiveBufferSize);
    if (bufReceive == nullptr)
    {
        free(szPassTmp);
        free(szAuth);
        return static_cast<int>(AzulaModuleState::Exiting);
    }

    if (strstr(reinterpret_cast<char*>(bufReceive), "I LOVE YOU\n")) // Используем reinterpret_cast
    {
        azula_write_error(AZULA_ERR_DEBUG_MODULE, "[%s] Login attempt successful.", MODULE_NAME);
        (*psLogin)->iResult = AzulaLoginResult::Success; // Используем enum class
        iRet = static_cast<int>(AzulaModuleState::Exiting); // Используем enum class и static_cast
    }
    else if (strstr(reinterpret_cast<char*>(bufReceive), "E PAM start error: Critical error - immediate abort\n"))
    {
        azula_write_error(AZULA_ERR_ERROR, "[%s] User (%s) does not exist.", MODULE_NAME, szLogin);
        (*psLogin)->iResult = AzulaLoginResult::Error;
        iRet = static_cast<int>(AzulaModuleState::Exiting);
    }
    else if (strstr(reinterpret_cast<char*>(bufReceive), "I HATE YOU\n"))
    {
        azula_write_error(AZULA_ERR_DEBUG_MODULE, "[%s] Login attempt failed.", MODULE_NAME);
        (*psLogin)->iResult = AzulaLoginResult::Fail;
        iRet = static_cast<int>( AzulaModuleState::New);
    }
    else
    {
        azula_write_error(AZULA_ERR_ERROR, "[%s] Unknown Error Message: %s", MODULE_NAME, bufReceive);
        (*psLogin)->iResult = AzulaLoginResult::Error;
        iRet = static_cast<int>(AzulaModuleState::Exiting);
    }
    azula_set_pass_result((*psLogin), szPassword);
    free(szPassTmp);
    free(szAuth);
    return(iRet);
}





































