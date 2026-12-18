# 사용자의 기존 프로젝트와 Top을 유지하며 본체를 등록하고 추가합니다.
# 이 파일을 읽는 것만으로는 프로젝트를 변경하지 않습니다.
namespace eval motion_option_b {
    variable bundle_root [file normalize [file join [file dirname [info script]] ..]]
}

proc motion_option_b::register_sources {} {
    variable bundle_root
    if {[current_project -quiet] eq ""} {
        error "먼저 상대 팀의 기존 Vivado 프로젝트를 여세요."
    }
    set fs [get_filesets sources_1]
    set saved_top [get_property TOP $fs]
    set bdfile [file normalize [file join $bundle_root bd motion_option_b_subsystem motion_option_b_subsystem.bd]]
    set existing_bd [get_files -quiet */motion_option_b_subsystem.bd]
    if {[llength $existing_bd] != 0} {
        error "동일 이름의 BD가 이미 있습니다. 기존 파일의 출처를 확인한 뒤 중복 등록을 피하세요: $existing_bd"
    }
    set repo_root [file join $bundle_root ip_repo]
    if {![file exists $bdfile]} { error "패키지 BD를 찾을 수 없습니다: $bdfile" }
    set repo_dirs [lsort [glob -nocomplain -types d [file join $repo_root *]]]
    if {[llength $repo_dirs] != 9} { error "사용자 IP 저장소 9개가 필요합니다." }
    foreach repo $repo_dirs {
        if {![file exists [file join $repo component.xml]]} {
            error "IP 정의 파일이 없습니다: $repo"
        }
    }
    # 기존 저장소를 보존합니다. 같은 VLNV가 중복되면 사용자가 선택된 경로를 확인해야 합니다.
    set repos [get_property IP_REPO_PATHS [current_project]]
    foreach repo $repo_dirs {
        if {[lsearch -exact $repos $repo] < 0} { lappend repos $repo }
    }
    set_property IP_REPO_PATHS $repos [current_project]
    update_ip_catalog
    add_files -norecurse $bdfile
    if {[get_property TOP $fs] ne $saved_top} { set_property TOP $saved_top $fs }
    puts "서브시스템 파일 등록 완료. 기존 Top: $saved_top"
    puts "동일 VLNV의 기존 IP가 있으면 IP Catalog에서 실제 저장소 경로를 확인하세요."
}

proc motion_option_b::insert {instance_name} {
    set parent_bd [current_bd_design -quiet]
    if {$parent_bd eq "" || $parent_bd eq "motion_option_b_subsystem"} {
        error "상대 팀의 기존 상위 BD를 열고 실행하세요."
    }
    if {![regexp {^[A-Za-z][A-Za-z0-9_]*$} $instance_name]} {
        error "인스턴스 이름은 영문자로 시작하는 영문/숫자/밑줄 이름이어야 합니다."
    }
    if {[llength [get_bd_cells -quiet $instance_name]] != 0} {
        error "같은 이름의 블록이 이미 있습니다: $instance_name"
    }
    if {[llength [get_files -quiet */motion_option_b_subsystem.bd]] != 1} {
        error "서브시스템 BD 파일을 먼저 등록하세요."
    }
    set saved_top [get_property TOP [get_filesets sources_1]]
    create_bd_cell -type container -reference motion_option_b_subsystem $instance_name
    if {[get_property TOP [get_filesets sources_1]] ne $saved_top} {
        set_property TOP $saved_top [get_filesets sources_1]
    }
    puts "블록 추가 완료: $instance_name. 기존 Top: $saved_top"
    puts "외부 배선과 주소는 INTEGRATION_KO.md를 따라 상대 설계에 맞게 연결하세요."
}
puts "도우미 정의 로드 완료. 등록: motion_option_b::register_sources"
puts "상위 BD에 추가: motion_option_b::insert motion_option_b_subs_0"
