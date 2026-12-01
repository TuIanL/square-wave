# 地图、扫描和回合测试随对应模块添加。

add_executable(common_interfaces_test common_interfaces_test.cpp)
target_link_libraries(common_interfaces_test PRIVATE square_wave_common)
add_test(NAME common.interfaces COMMAND common_interfaces_test)
