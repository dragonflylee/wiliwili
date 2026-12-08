//
// Created by fang on 2022/7/28.
//

#include "bilibili.h"
#include "presenter/mine_history.hpp"
#include "borealis/core/i18n.hpp"
#include "borealis/core/thread.hpp"
#include "utils/config_helper.hpp"

using namespace brls::literals;

void MineHistoryRequest::onHistoryList(const bilibili::HistoryVideoResultWrapper &result) {}

void MineHistoryRequest::onError(const std::string &error) {}

void MineHistoryRequest::onClearHistory() {}

void MineHistoryRequest::requestData(bool refresh) {
    CHECK_REQUEST
    if (refresh) this->cursor = bilibili::HistoryVideoListCursor();
    this->requestHistoryVideoList();
}

void MineHistoryRequest::requestHistoryVideoList() {
    std::string mid = ProgramConfig::instance().getUserID();
    if (mid.empty() || mid == "0") {
        this->onError("wiliwili/home/common/no_login"_i18n);
        return;
    }
    CHECK_AND_SET_REQUEST
    ASYNC_RETAIN
    BILI::get_my_history(
        cursor,
        [ASYNC_TOKEN](const bilibili::HistoryVideoResultWrapper &result) {
            brls::sync([ASYNC_TOKEN, result]() {
                ASYNC_RELEASE
                UNSET_REQUEST
                this->onHistoryList(result);
                this->cursor = result.cursor;
            });
        },
        [ASYNC_TOKEN](BILI_ERR) {
            UNSET_REQUEST
            brls::sync([ASYNC_TOKEN, error]() {
                ASYNC_RELEASE
                this->onError(error);
            });
        });
}

void MineHistoryRequest::requestClearHistory() {
    if (this->requesting) return;
    std::string mid = ProgramConfig::instance().getUserID();
    if (mid.empty() || mid == "0") {
        this->onError("wiliwili/home/common/no_login"_i18n);
        return;
    }
    std::string csrf = ProgramConfig::instance().getCSRF();
    if (csrf.empty()) {
        this->onError("wiliwili/home/common/no_login"_i18n);
        return;
    }
    SET_REQUEST
    ASYNC_RETAIN
    BILI::clear_my_history(
        csrf,
        [ASYNC_TOKEN]() {
            brls::sync([ASYNC_TOKEN]() {
                ASYNC_RELEASE
                UNSET_REQUEST
                this->cursor = bilibili::HistoryVideoListCursor();
                this->onClearHistory();
            });
        },
        [ASYNC_TOKEN](BILI_ERR) {
            UNSET_REQUEST
            brls::sync([ASYNC_TOKEN, error]() {
                ASYNC_RELEASE
                this->onError(error);
            });
        });
}