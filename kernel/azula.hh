#pragma once

#ifndef AZULA_AZULA_HH
#define AZULA_AZULA_HH

#include <cstdio>
#include <cstdarg>
#include <unistd.h>
#include <cstdlib>
#include <pthread.h>
#include <semaphore.h>
#include <cstring>
#include <strings.h>
#include <cerrno>
#include <ctime>
#include <cmath>

#include "azula_trace.hh"
#include "azula_net.hh"
#include "azula_thread_pool.hh"
#include "azula_thread_ssl.hh"

#ifdef HAVE_CONFIG_H
  #include <config.h>
#endif

#ifdef HAVE_LIBSSL
  #include <openssl/crypto.h>
  #include <openssl/provider.h>
#endif

inline constexpr const char* AZULA_PROGRAM = "AZULA";
#ifndef VERSION
inline constexpr const char* AZULA_VERSION = "1.0";
#endif
inline constexpr const char* AZULA_AUTHOR = "Tawheed Network";
inline constexpr const char* AZULA_EMAIL = "Al Muwaheeden";
inline constexpr const char* AZULA_WWW = "Al Muntaqim";


enum class AzulaResult
{
    Success = 0,
    Failure = -1
};

enum class AzulaListType : int {
    Unset = 0,
    Single = 1,
    File = 2,
    Combo = 3,
    Pwdump = 4
};

enum class AzulaUserLoginStatus : int {
    Unset = 0,
    Null = 1,
    Username = 2,
    Local = 3,
    Global = 4,
    Done = 5,
    PassAuditComplete = 6
};

enum class AzulaHostLoginStatus : int {
    Unset = 0,
    Normal = 1,
    Missed = 2,
    Done = 3,
    Error = 4
};

enum class AzulaCredentialStatus : int {
    SameUser = 1,
    NewUser = 2,
    Done = 3
};

enum class AzulaLoginResult : int {
    Unknown = 1,
    Success = 2,
    Fail = 3,
    Error = 4
};

enum class AzulaAuditStatus : int {
    InProgress = 0,
    Complete = 1
};

enum class AzulaListStatus : int {
    InProgress = 0,
    Complete = 1
};

enum class AzulaFoundPairExitFlag : int {
    ExitHost = 1,
    ExitAudit = 2
};

enum class AzulaParallelLoginFlag : int {
    User = 1,
    Password = 2
};

enum class AzulaAuditAbortFlag : int {
    Abort = 1
};


[[nodiscard]]
constexpr size_t AZULA_MAX_BUF_SIZE() noexcept
{
    return 16384;
}

#ifndef INADDR_NONE
#define INADDR_NONE ((unsigned long) -1)
#endif

#ifndef INET_ADDRSTRLEN
#define INET_ADDRSTRLEN 16
#endif

inline constexpr unsigned int AZULA_POOL_THREAD_LINGER = 1;


#define AZULA_FREE(X) do { if ((X) != nullptr ) { std::free((X)); (X) = nullptr; }} while(0)


struct AzulaSPass
{
    struct AzulaSPass *psPassNext = nullptr;
    char *pPass = nullptr;
};

struct AzulaSUser {
    struct sUser *psUserNext = nullptr;
    char *pUser = nullptr;
    struct sPass *psPass = nullptr;
    struct sPass *psPassCurrent = nullptr;
    struct sPass *psPassPrevTmp = nullptr;
    char *pPass = nullptr;
    int iPassCnt = 0;
    int iLoginsDone = 0;
    AzulaUserLoginStatus iPassStatus = AzulaUserLoginStatus::Unset;
    int iId = 0;
};

struct AzulaSHost {
    struct AzulaSHost *psHostNext = nullptr;
    char *pHost = nullptr;
    bool iUseSSL = false;
    int iPortOverride = 0;
    int iTimeout = 0;
    int iRetryWait = 0;
    int iRetries = 0;
    sUser *psUser = nullptr;
    sUser *psUserCurrent = nullptr;
    sUser *psUserPrevTmp = nullptr;
    int iUserCnt = 0;
    int iUserPassCnt = 0;
    int iUsersDone = 0;
    AzulaHostLoginStatus iUserStatus = AzulaHostLoginStatus::Unset;
    int iId = 0;
};


struct AzulaSCredentialSet {
    struct AzulaSCredentialSet *psCredentialSetNext = nullptr;
    struct AzulaSUser *psUser = nullptr;
    char *pPass = nullptr;
    AzulaCredentialStatus iStatus = AzulaCredentialStatus::SameUser;
};

struct AzulaSServer {
    struct __sAudit *psAudit = nullptr;
    struct AzulaSHost *psHost = nullptr;
    char *pHostIP = nullptr;
    bool iValidPairFound = false;
    int iId = 0;
    int iLoginCnt = 0;
    int iLoginsDone = 0;
    AzulaSCredentialSet *psCredentialSetMissed = nullptr;
    AzulaSCredentialSet *psCredentialSetMissedCurrent = nullptr;
    AzulaSCredentialSet *psCredentialSetMissedTail = nullptr;
    int iCredentialsMissed = 0;
    pthread_mutex_t ptmMutex = PTHREAD_MUTEX_INITIALIZER;
};

struct AzulaSLogin {
    struct AzulaSServer *psServer = nullptr;
    struct AzulaSUser *psUser = nullptr;
    AzulaLoginResult iResult = AzulaLoginResult::Unknown;
    char *pErrorMsg = nullptr;
    int iId = 0;
    int iLoginsDone = 0;
};

struct AzulaSAudit {
    char *pOptHost = nullptr;
    char *pOptUser = nullptr;
    char *pOptPass = nullptr;
    char *pOptCombo = nullptr;
    char *pOptOutput = nullptr;
    char *pOptResume = nullptr;
    char *pModuleName = nullptr;
    char *pGlobalHost = nullptr;
    char *pGlobalUser = nullptr;
    char *pGlobalPass = nullptr;
    char *pGlobalCombo = nullptr;
    char *pHostFile = nullptr;
    char *pUserFile = nullptr;
    char *pPassFile = nullptr;
    char *pComboFile = nullptr;
    int iHostCnt = 0;
    int iUserCnt = 0;
    int iPassCnt = 0;
    int iComboCnt = 0;
    int iServerCnt = 0;
    int iLoginCnt = 0;
    int iHostsDone = 0;
    int iPortOverride = 0;
    bool iUseSSL = false;
    int iTimeout = 0;
    int iRetryWait = 0;
    int iRetries = 0;
    int iSocketWait = 0;
    AzulaListType HostType = AzulaListType::Unset;
    AzulaListType UserType = AzulaListType::Unset;
    AzulaListType PassType = AzulaListType::Unset;
    int iShowModuleHelp = 0;
    char *pComboEntryTmp = nullptr;
    AzulaListStatus iHostListFlag = AzulaListStatus::InProgress;
    AzulaListStatus iUserListFlag = AzulaListStatus::InProgress;
    AzulaAuditStatus iAuditFlag = AzulaAuditStatus::InProgress;
    bool iPasswordBlankFlag = false;
    bool iPasswordUsernameFlag = false;
    AzulaFoundPairExitFlag iFoundPairExitFlag = AzulaFoundPairExitFlag::ExitHost;
    AzulaParallelLoginFlag iParallelLoginFlag = AzulaParallelLoginFlag::User;
    bool iValidPairFound = false;
    AzulaAuditAbortFlag iStatus = AzulaAuditAbortFlag::Abort;
    AzulaSHost *psHostRoot = nullptr;
    azula_thr_pool_t *server_pool = nullptr;
    pthread_mutex_t ptmMutex = PTHREAD_MUTEX_INITIALIZER;
};

struct AzulaSModuleStart {
    char*   szModuleName = nullptr;
    sLogin* pLogin = nullptr;
    int     argc = 0;
    char**  argv = nullptr;
};

extern FILE *pOutputFile;
extern pthread_mutex_t ptmFileMutex;
extern int iVerboseLevel;
extern int iErrorLevel;


void azula_list_modules(char* arrPaths[], int nTerminateNow) noexcept;
int azula_invoke_module(char* pModuleName, AzulaSLogin* pLogin, int argc, char* argv[]) noexcept;
int azula_get_next_credSet(AzulaSLogin *_psLogin, AzulaSCredentialSet *_psCredSet) noexcept;
void azula_set_pass_result(AzulaSLogin *_psLogin, char *_pPass) noexcept;
int azula_add_missed_credSet(AzulaSLogin *_psLogin, AzulaSCredentialSet *_psCredSet) noexcept;

#endif //AZULA_AZULA_HH

