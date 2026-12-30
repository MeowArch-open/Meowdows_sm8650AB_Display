        Device (ZDIS)
        {
            Name (_HID, "ZRN0155")
            Name (_UID, 0x02)
            Name (_CLS, Package (3) { 0x03, Zero, Zero })
            Name (_CCA, One)
            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0xFC400000, 0x01194000)
                Memory32Fixed (ReadWrite, 0x0AE36000, 0x1000)
                Memory32Fixed (ReadWrite, 0x0AE94000, 0x1000)
                Memory32Fixed (ReadWrite, 0xFD600000, 0x01194000)
                Memory32Fixed (ReadWrite, 0x0AE05000, 0x00001000)
                Memory32Fixed (ReadWrite, 0x0AE07000, 0x00001000)
                Memory32Fixed (ReadWrite, 0x0AE16000, 0x00001000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) {115}
            })
        }
