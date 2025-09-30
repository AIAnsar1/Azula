#pragma once

#include <sys/types.h>
#include <libgen.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstdint>

#include "kernel/azula_module.hh"



#ifdef HAVE_LIBAFPFS

    // --- Включаем заголовки LIBAFPFS ---
    #include <afpfs-ng/afp.h>
    #include <afpfs-ng/afp_protocol.h>

    // --- Константы ---
    #define PORT_AFP  548

    // --- Структуры данных ---
    // Используем struct без полей, как в оригинале
    struct ModuleData {
        // Пока что пустая структура, как в оригинале
        // Можно добавить поля, если потребуется хранить состояние модуля
    };

    // --- Перечисления ---
    // Используем enum class для строгой типизации
    enum class ModuleState : std::int32_t {
        New = 0,
        Running = 1,
        Exiting = 2,
        Complete = 3
    };

    // --- Вспомогательные функции (объявления) ---
    // Используем static для внутренних функций, чтобы они были видны только в этом файле
    static int tryLogin(sLogin** login, char* szLogin, char* szPassword) noexcept;
    static int initModule(sLogin* login) noexcept;
    static int server_subconnect(struct afp_url url) noexcept;
    // static void stdout_log_for_medusa(void * priv, enum loglevels loglevel, int logtype, const char *message) noexcept;
    // Объявление функции обратного вызова для libafpclient
    static void stdout_log_for_medusa(void * priv, enum loglevels loglevel, int logtype, const char *message) noexcept;

    // --- Глобальные переменные (внутренние) ---
    // Используем static для глобальных переменных, чтобы они были видны только в этом файле
    static struct libafpclient afpclient = {
            .unmount_volume = nullptr,
            .log_for_client = stdout_log_for_medusa,
            .forced_ending_hook = nullptr,
            .scan_extra_fds = nullptr,
            .loop_started = nullptr ,
    };

    // --- Реализация функций модуля ---

    // Tell medusa how many parameters this module allows
    extern "C" int getParamNumber() noexcept
    {
        return 0;    // we don't need no stinking parameters
    }

    // Displays information about the module and how it must be used
    extern "C" void summaryUsage(char **ppszSummary) noexcept
    {
        // Memory for ppszSummary will be allocated here - caller is responsible for freeing it
        int  iLength = 0;

        if (*ppszSummary == nullptr)
        {
            iLength = static_cast<int>(strlen(MODULE_SUMMARY_USAGE) + strlen(MODULE_VERSION) + strlen(MODULE_SUMMARY_FORMAT) + 1);
            *ppszSummary = static_cast<char*>(malloc(static_cast<std::size_t>(iLength))); // Используем static_cast
            if (*ppszSummary == nullptr) { // Проверка на неудачное выделение памяти
                azula_write_error(AZULA_ERR_ERROR, "%s reports an error in summaryUsage() : malloc failed", MODULE_NAME);
                return;
            }
            memset(*ppszSummary, 0, static_cast<std::size_t>(iLength));
            snprintf(*ppszSummary, static_cast<std::size_t>(iLength), MODULE_SUMMARY_FORMAT, MODULE_SUMMARY_USAGE, MODULE_VERSION);
        }
        else
        {
            azula_write_error(AZULA_ERR_ERROR, "%s reports an error in summaryUsage() : ppszSummary must be NULL when called", MODULE_NAME);
        }
    }

    /* Display module usage information */
    extern "C" void showUsage() noexcept
    {
        azula_write_verbose(AZULA_VB_NONE, "%s (%s) %s :: %s\n", MODULE_NAME, MODULE_VERSION, MODULE_AUTHOR, MODULE_SUMMARY_USAGE);
    }

    // The "main" of the medusa module world - this is what gets called to actually do the work
    extern "C" int go(sLogin* logins, int argc, char *argv[]) noexcept
    {
        int i = 0;
        char *strtok_ptr = nullptr, *pOpt = nullptr, *pOptTmp = nullptr;
        ModuleData *psSessionData = nullptr;
        psSessionData = static_cast<ModuleData*>(malloc(sizeof(ModuleData))); // Используем static_cast
        if (psSessionData == nullptr) { // Проверка на неудачное выделение памяти
            azula_write_error(AZULA_ERR_ERROR, "%s reports an error in go() : malloc failed", MODULE_NAME);
            return MedusaResult::Failure; // Используем enum class
        }
        memset(psSessionData, 0, sizeof(ModuleData));

        if (argc != 0)
        {
            azula_write_error(AZULA_ERR_ERROR, "%s: Incorrect number of parameters passed to module (%d). Use \"-q\" option to display module usage.", MODULE_NAME, argc);
            FREE(psSessionData); // Используем макрос FREE
            return MedusaResult::Failure; // Используем enum class
        }
        else
        {
            // Parameters are good - make module go now
            azula_write_error(ErrorLevel::DebugModule, "OMG teh %s module has been called!!", MODULE_NAME);

            for (i=0; i<argc; i++) {
                pOptTmp = static_cast<char*>(malloc(strlen(argv[i]) + 1)); // Используем static_cast
                if (pOptTmp == nullptr) { // Проверка на неудачное выделение памяти
                    azula_write_error(AZULA_ERR_ERROR, "%s reports an error in go() : malloc failed", MODULE_NAME);
                    FREE(psSessionData); // Используем макрос FREE
                    return MedusaResult::Failure; // Используем enum class
                }
                memset(pOptTmp, 0, strlen(argv[i]) + 1);
                strncpy(pOptTmp, argv[i], strlen(argv[i])); // strncpy безопасен, если размер буфера правильный
                // Убедимся, что строка завершена нулём, на случай если strncpy скопировал ровно столько символов, сколько есть в источнике
                pOptTmp[strlen(argv[i])] = '\0';
                azula_write_error(ErrorLevel::DebugModule, "Processing complete option: %s", pOptTmp);
                pOpt = strtok_r(pOptTmp, ":", &strtok_ptr);
                azula_write_error(ErrorLevel::DebugModule, "Processing option: %s", pOpt);
                FREE(pOptTmp); // Используем макрос FREE
            }

            initModule(logins);
        }

        FREE(psSessionData); // Используем макрос FREE
        return MedusaResult::Success; // Используем enum class
    }

    int initModule(sLogin* psLogin) noexcept
    {
        int hSocket = -1;
        ModuleState nState = ModuleState::New; // Используем enum class
        sCredentialSet *psCredSet = nullptr;
        sConnectParams params{};

        psCredSet = static_cast<sCredentialSet*>(malloc(sizeof(sCredentialSet))); // Используем static_cast
        if (psCredSet == nullptr) { // Проверка на неудачное выделение памяти
            azula_write_error(AZULA_ERR_ERROR, "[%s] Error in initModule() : malloc failed", MODULE_NAME);
            return MedusaResult::Failure; // Используем enum class
        }
        memset(psCredSet, 0, sizeof(sCredentialSet));

        if (getNextCredSet(psLogin, psCredSet) == MedusaResult::Failure) // Используем enum class
        {
            azula_write_error(AZULA_ERR_ERROR, "[%s] Error retrieving next credential set to test.", MODULE_NAME);
            nState = ModuleState::Complete; // Используем enum class
        }
        else if (psCredSet->psUser)
        {
            azula_write_error(ErrorLevel::DebugModule, "[%s] module started for host: %s user: %s", MODULE_NAME, psLogin->psServer->pHostIP, psCredSet->psUser->pUser);
        }
        else
        {
            azula_write_error(ErrorLevel::DebugModule, "[%s] module started for host: %s - no more available users to test.", MODULE_NAME);
            nState = ModuleState::Complete; // Используем enum class
        }

        memset(&params, 0, sizeof(sConnectParams));

        if (psLogin->psServer->psAudit->iPortOverride > 0)
            params.nPort = psLogin->psServer->psAudit->iPortOverride;
        else
            params.nPort = PORT_AFP;

        initConnectionParams(psLogin, &params);

        while (nState != ModuleState::Complete) // Используем enum class
        {
            switch(nState)
            {
                case ModuleState::New: // Используем enum class
                    // Already have an open socket - close it
                    if (hSocket > 0)
                        medusaDisconnect(hSocket);

                    hSocket = medusaConnect(&params);
                    if (hSocket < 0)
                    {
                        azula_write_error(ErrorLevel::Notice, "[%s] failed to connect, port %d was not open on %s", MODULE_NAME, params.nPort, psLogin->psServer->pHostIP);
                        psLogin->iResult = LoginResult::Unknown; // Используем enum class
                        FREE(psCredSet); // Используем макрос FREE
                        return MedusaResult::Failure; // Используем enum class
                    }

                    nState = ModuleState::Running; // Используем enum class
                    break;
                case ModuleState::Running: // Используем enum class
                    nState = static_cast<ModuleState>(tryLogin(&psLogin, psCredSet->psUser->pUser, psCredSet->pPass)); // Используем enum class и static_cast

                    if (psLogin->iResult != LoginResult::Unknown) // Используем enum class
                    {
                        if (getNextCredSet(psLogin, psCredSet) == MedusaResult::Failure) // Используем enum class
                        {
                            azula_write_error(AZULA_ERR_ERROR, "[%s] Error retrieving next credential set to test.", MODULE_NAME);
                            nState = ModuleState::Exiting; // Используем enum class
                        }
                        else
                        {
                            if (psCredSet->iStatus == CredentialStatus::Done) // Используем enum class
                            {
                                azula_write_error(ErrorLevel::DebugModule, "[%s] No more available credential sets to test.", MODULE_NAME);
                                nState = ModuleState::Exiting; // Используем enum class
                            }
                            else if (psCredSet->iStatus == CredentialStatus::NewUser) // Используем enum class
                            {
                                azula_write_error(ErrorLevel::DebugModule, "[%s] Starting testing for new user: %s.", MODULE_NAME, psCredSet->psUser->pUser);
                                nState = ModuleState::New; // Используем enum class
                            }
                            else
                                azula_write_error(ErrorLevel::DebugModule, "[%s] Next credential set - user: %s password: %s", MODULE_NAME, psCredSet->psUser->pUser, psCredSet->pPass);
                        }
                    }
                    break;
                case ModuleState::Exiting: // Используем enum class
                    if (hSocket > 0)
                        medusaDisconnect(hSocket);
                    hSocket = -1;
                    nState = ModuleState::Complete; // Используем enum class
                    break;
                default:
                    azula_write_error(ErrorLevel::Critical, "Unknown %s module state %d", MODULE_NAME, static_cast<int>(nState)); // Используем static_cast для enum class
                    if (hSocket > 0)
                        medusaDisconnect(hSocket);
                    hSocket = -1;
                    psLogin->iResult = LoginResult::Unknown; // Используем enum class
                    FREE(psCredSet); // Используем макрос FREE
                    return MedusaResult::Failure; // Используем enum class
            }
        }

        FREE(psCredSet); // Используем макрос FREE
        return MedusaResult::Success; // Используем enum class
    }

    /* Module Specific Functions */

    static int server_subconnect(struct afp_url url) noexcept
    {
        struct afp_connection_request *conn_req = nullptr;
        struct afp_server * server = nullptr;

        conn_req = static_cast<struct afp_connection_request*>(malloc(sizeof(struct afp_connection_request))); // Используем static_cast
        if (conn_req == nullptr) { // Проверка на неудачное выделение памяти
            azula_write_error(AZULA_ERR_ERROR, "[%s] Error in server_subconnect() : malloc failed for conn_req", MODULE_NAME);
            return MedusaResult::Failure; // Используем enum class
        }
        server = static_cast<struct afp_server*>(malloc(sizeof(struct afp_server))); // Используем static_cast
        if (server == nullptr) { // Проверка на неудачное выделение памяти
            azula_write_error(AZULA_ERR_ERROR, "[%s] Error in server_subconnect() : malloc failed for server", MODULE_NAME);
            FREE(conn_req); // Используем макрос FREE
            return MedusaResult::Failure; // Используем enum class
        }

        memset(conn_req, 0, sizeof(struct afp_connection_request));

        conn_req->url=url;
        conn_req->url.requested_version=31;

        azula_write_error(ErrorLevel::DebugModule, "[%s] AFP connection - username: %s password: %s server: %s", MODULE_NAME, url.username, url.password, url.servername);

        if (strlen(url.uamname) > 0)
        {
            if ((conn_req->uam_mask = find_uam_by_name(url.uamname)) == 0) {
                azula_write_error(AZULA_ERR_ERROR, "[%s] Unknown UAM: %s", MODULE_NAME, url.uamname);
                FREE(conn_req); // Используем макрос FREE
                FREE(server); // Используем макрос FREE
                return MedusaResult::Failure; // Используем enum class
            }
        }
        else
        {
            conn_req->uam_mask=default_uams_mask();
        }

        azula_write_error(ErrorLevel::DebugModule, "[%s] Initiating connection attempt.", MODULE_NAME);
        if ((server = afp_server_full_connect(nullptr, conn_req)) == nullptr)
        {
            FREE(conn_req); // Используем макрос FREE
            FREE(server); // Используем макрос FREE
            return MedusaResult::Failure; // Используем enum class
        }

        azula_write_error(ErrorLevel::DebugModule, "[%s] Connected to server: %s via UAM: %s", MODULE_NAME, server->server_name_printable, uam_bitmap_to_string(server->using_uam));

        FREE(conn_req); // Используем макрос FREE
        FREE(server); // Используем макрос FREE

        return MedusaResult::Success; // Используем enum class
    }

    /* This is to replace the afp library log callback function with a more medusa friendly one */
    static void stdout_log_for_medusa(void * priv __attribute__((unused)), enum loglevels loglevel __attribute__((unused)), int logtype __attribute__((unused)), const char *message) noexcept
    {
        azula_write_error(ErrorLevel::DebugModule, "[%s] libafpclient message: %s", MODULE_NAME, message);
    }

    static int tryLogin(sLogin** psLogin, char* szLogin, char* szPassword) noexcept
    {
        int iRet = 0;
        struct afp_url tmpurl{};

        /* Build AFP authentication request */
        libafpclient_register(&afpclient);
        afp_main_quick_startup(nullptr);
        init_uams();
        afp_default_url(&tmpurl);

        // Проверка на nullptr для (*psLogin)
        if (*psLogin == nullptr) {
            azula_write_error(AZULA_ERR_ERROR, "[%s] Error in tryLogin() : psLogin is nullptr", MODULE_NAME);
            return static_cast<int>(ModuleState::Exiting); // Возвращаем код состояния
        }

        // Проверка на nullptr для (*psLogin)->psServer
        if ((*psLogin)->psServer == nullptr) {
            azula_write_error(AZULA_ERR_ERROR, "[%s] Error in tryLogin() : psServer is nullptr", MODULE_NAME);
            return static_cast<int>(ModuleState::Exiting); // Возвращаем код состояния
        }

        // Проверка на nullptr для (*psLogin)->psServer->pHostIP
        if ((*psLogin)->psServer->pHostIP == nullptr) {
            azula_write_error(AZULA_ERR_ERROR, "[%s] Error in tryLogin() : pHostIP is nullptr", MODULE_NAME);
            return static_cast<int>(ModuleState::Exiting); // Возвращаем код состояния
        }

        memcpy(&tmpurl.servername, (*psLogin)->psServer->pHostIP, AFP_SERVER_NAME_LEN);
        memcpy(&tmpurl.username, szLogin, AFP_MAX_USERNAME_LEN);
        memcpy(&tmpurl.password, szPassword, AFP_MAX_PASSWORD_LEN);

        if ( server_subconnect(tmpurl) == MedusaResult::Success ) // Используем enum class
        {
            azula_write_error(ErrorLevel::DebugModule, "[%s] Login attempt successful.", MODULE_NAME);
            (*psLogin)->iResult = LoginResult::Success; // Используем enum class
            iRet = static_cast<int>(ModuleState::Exiting); // Используем enum class и static_cast
        }
        else
        {
            azula_write_error(ErrorLevel::DebugModule, "[%s] Login attempt failed.", MODULE_NAME);
            (*psLogin)->iResult = LoginResult::Fail; // Используем enum class
            iRet = static_cast<int>(ModuleState::Running); // Используем enum class и static_cast
        }

        setPassResult((*psLogin), szPassword);

        return(iRet);
    }

#else // Если HAVE_LIBAFPFS не определён

    // --- Реализация функций модуля, если LIBAFPFS недоступен ---

    void azula_summary_usage(char **ppszSummary) noexcept
    {
        int  iLength = 0;


        if (*ppszSummary == nullptr)
        {
            iLength = static_cast<int>(strlen(MODULE_SUMMARY_USAGE) + strlen(MODULE_VERSION) + strlen(MODULE_SUMMARY_FORMAT) + strlen(LIBAFP_WARNING) + 1);
            *ppszSummary = static_cast<char*>(malloc(static_cast<std::size_t>(iLength))); // Используем static_cast
            if (*ppszSummary == nullptr)
            {
                azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s reports an error in summaryUsage() : malloc failed", MODULE_NAME);
                return;
            }
            memset(*ppszSummary, 0, static_cast<std::size_t>(iLength));
            snprintf(*ppszSummary, static_cast<std::size_t>(iLength), MODULE_SUMMARY_FORMAT_WARN, MODULE_SUMMARY_USAGE, MODULE_VERSION, LIBAFP_WARNING);
        }
        else
        {
            azula_write_error(AZULA_ERR_ERROR, "[ ETA ]: %s reports an error in summaryUsage() : ppszSummary must be NULL when called", MODULE_NAME);
        }
    }

    void azula_show_usage() noexcept
    {
        azula_write_verbose(AZULA_VB_NONE, "[ ETA ]: %s (%s) %s :: %s\n", MODULE_NAME, MODULE_VERSION, MODULE_AUTHOR, MODULE_SUMMARY_USAGE);
        azula_write_verbose(AZULA_VB_NONE, "[ ETA ]: ** Module was not properly built. Are the afpfs-ng headers and static library installed correctly? **");
        azula_write_verbose(AZULA_VB_NONE, "");
    }

    int azula_go(AzulaSLogin* logins, int argc, char *argv[]) noexcept
    {
        azula_write_verbose(AZULA_VB_NONE, "[ ETA ]: %s (%s) %s :: %s\n", MODULE_NAME, MODULE_VERSION, MODULE_AUTHOR, MODULE_SUMMARY_USAGE);
        azula_write_verbose(AZULA_VB_NONE, "[ ETA ]: ** Module was not properly built. Are the afpfs-ng headers and static library installed correctly? **");
        azula_write_verbose(AZULA_VB_NONE, "");
        return AzulaResult::Failure; // Используем enum class
    }

#endif // HAVE_LIBAFPFS


















































