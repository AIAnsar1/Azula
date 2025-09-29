#pragma once

#ifndef AZULA_AZULA_MODULE_HH
#define AZULA_AZULA_MODULE_HH



#include "azula_net.hh"
#include "azula.hh"
#include "azula_trace.hh"
#include "azula_utils.hh"

using azula_function_getParamNumber = int (*)() noexcept;
using azula_function_summaryUsage = void (*)(char**) noexcept;
using azula_function_showUsage = void (*)() noexcept;
using azula_function_go = int (*)(sLogin*, int, char*[]) noexcept;


inline constexpr const char* AZULA_MODULE_EXTENSION = ".mod";


void azula_init_connection_params(sLogin* pLogin, AzulaSConnectParams* pParams) noexcept;
int azula_get_param_number() noexcept;
void azula_summary_usage(char **szUsage) noexcept;
void azula_show_usage() noexcept;
int azula_go(sLogin* logins, int argc, char *argv[]) noexcept;



















#endif //AZULA_AZULA_MODULE_HH

