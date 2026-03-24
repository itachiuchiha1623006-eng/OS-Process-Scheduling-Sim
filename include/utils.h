#pragma once
#include "scheduler.h"
#include <string>


void export_json(const ScheduleResult& r, const std::string& path);


void export_csv_row(const ScheduleResult& r, const std::string& path, bool header);

void print_summary(const ScheduleResult& r);
