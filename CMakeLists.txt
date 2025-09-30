cmake_minimum_required(VERSION 4.0)
project(Azula)

set(CMAKE_CXX_STANDARD 23)

add_executable(Azula main.cpp
        kernel/azula_support.hh
        kernel/azula.hh
        kernel/azula_trace.hh
        kernel/azula_thread_ssl.hh
        kernel/azula_thread_pool.hh
        kernel/azula_net.hh
        azula_lists.cc
        kernel/uthash.h
        azula_support.cc
        kernel/ntlm.h
        kernel/sha1.h
        kernel/smbnt.h
        kernel/hmacmd5.h
        kernel/d3des.h
        kernel/http-digest.h
        kernel/azula_module.hh
        azula_trace.cc
        azula_thread_ssl.cc
        azula_thread_pool.cc
        azula_net.cc
        azula_afp.cc
        azula_cvs.cc
        d3des.c
        hmacmd5.c
        http_digest.c
        azula_http.cc
        azula_imap.cc
        azula_mssql.cc
        azula_mysql.cc
        azula_ncp.cc
        azula_nntp.cc
        ntlm.c
        azula_pop3.cc
        azula_postgres.cc
        azula_rdp.cc
        azula_rexec.cc
        azula_rlogin.cc
        smbnt-smb2.c
        azula_web_form.cc
        azula_wrapper.cc
)
