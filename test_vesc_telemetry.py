
import asyncio
from bleak import BleakScanner, BleakClient

DEVICE_NAME = "Skateboard_ESP32"
TELEMETRY_UUID = "abcd1234-5678-1234-5678-abcdef123456"


def on_telemetry(sender, data):
    print("VESC Telemetry:", data.decode("utf-8"))


async def main():
    print("Searching for ESP32...")

    device = await BleakScanner.find_device_by_name(
        DEVICE_NAME, timeout=15.0
    )

    if device is None:
        print("ESP32 not found!")
        return

    async with BleakClient(
    device,
    winrt={"use_cached_services": False}
) as client:
        print("Connected!")

        print("\nAvailable Bluetooth services:")

        for service in client.services:
            print("Service:", service.uuid)
            for characteristic in service.characteristics:
                print("  Characteristic:", characteristic.uuid)

        initial = await client.read_gatt_char(TELEMETRY_UUID)
        print("Initial telemetry:", initial.decode("utf-8"))

        await client.start_notify(
            TELEMETRY_UUID, on_telemetry
        )

        print("Listening for VESC telemetry for 15 seconds...")
        await asyncio.sleep(15)

        await client.stop_notify(TELEMETRY_UUID)

    print("Test complete!")


asyncio.run(main())
