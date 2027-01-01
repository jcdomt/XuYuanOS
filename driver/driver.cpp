#include <driver/driver.h>
#include <utils/wson.h>
#include <board/board.h>
#include <utils/string.h>

// 链接脚本导出的驱动初始化函数表边界
extern DeviceDriverEntry __driver_init_start[];
extern DeviceDriverEntry __driver_init_end[];

bool driver_init_all()
{
    // 通过 wson 解析设备树，并用 WsonObject 加载对应驱动
    wson::WsonObject devices_wson = wson::LoadWson(DEVICE_WSON);
    if (!devices_wson.valid()) return false;
    auto children = devices_wson.children();
    wson::WsonChild child;

    while (children.next(child)) {
        if (child.type != WsonType::Object)
            continue;

        for (auto *e = __driver_init_start; e != __driver_init_end; ++e) {
            const char *name = e->device_name;
            size_t i = 0;
            while (i < child.nameLength && name[i] == child.name[i])
                ++i;

            // 长度和内容都相等；短注册名会在遇到 '\0' 时停止比较。
            if (i != child.nameLength || name[i] != '\0')
                continue;

            auto node = devices_wson.getWson(name);
            if (node.valid())
                (*e->fn)(node);
        }
    }

    return true;
        
}

void DeviceDriver::setName(const char* n)
{
    int i = 0;
    for (; i < (int)sizeof(name) - 1 && n[i]; ++i)
        name[i] = n[i];
    name[i] = '\0';
}

int DriverClass::Register(DeviceDriver* driver)
{
    if (driver == nullptr || count >= MAX_DEVICES)
        return -1;

    devices[count] = driver;
    return count++;
}

DeviceDriver* DriverClass::Get(int index)
{
    if (index < 0 || index >= count)
        return nullptr;
    return devices[index];
}

DeviceDriver* DriverClass::GetDefault()
{
    if (count == 0)
        return nullptr;
    return devices[default_index];
}

bool DriverClass::SetDefault(int index)
{
    if (index < 0 || index >= count)
        return false;
    default_index = index;
    return true;
}

volatile U32& mmio32(U64 base, U32 offset)
{
    return *reinterpret_cast<volatile U32*>(base + offset);
}