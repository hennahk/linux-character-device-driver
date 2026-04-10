Linux Character Device Driver
=============================

 Overview
-----------

This project implements a **Linux Character Device Driver** that:

-   Accepts parameters: `kernel_version` and `time`
-   Verifies kernel version compatibility
-   Creates a device file `/dev/mydevice`
-   Enforces **ordered operations**:
    1.  Read from device
    2.  Write username to device
-   Ensures operations are completed within a given **time limit**

* * * * *

 Features
-----------

-   ✔ Kernel version validation using `LINUX_VERSION_CODE`
-   ✔ Dynamic device creation using `cdev`
-   ✔ Read/Write operations from userspace
-   ✔ Time constraint using `jiffies`
-   ✔ Order validation (read → write)
-   ✔ Success/Failure detection on module removal

* * * * *

 Files
--------

mymodule.c     → Driver source code\
Makefile       → Build instructions\
README.md      → Documentation

* * * * *

 Build Instructions
----------------------

make

* * * * *

 How to Run
-------------

### 1\. Insert Module

sudo insmod mymodule.ko kernel_version=6,17 time=30

* * * * *

### 2\. Give Permissions

sudo  chmod  666 /dev/mydevice

* * * * *

### 3\. Perform Operations

####  Correct Order (Success Case)

cat /dev/mydevice\
echo yourname > /dev/mydevice\
sudo rmmod mymodule

* * * * *

####  Wrong Order (Failure Case)

echo yourname > /dev/mydevice

* * * * *

####  Time Exceeded (Failure Case)

(wait longer than given time)\
echo yourname > /dev/mydevice

* * * * *

 Expected Outputs
-------------------

###  Success

Read done\
Write done\
Successfully completed within time. User: yourname\
Module removed

* * * * *

###  Failure (Wrong Order / Timeout)

Write before read → FAIL\
Failed to complete within time or order incorrect\
Module removed

* * * * *

 Working Explanation
----------------------

-   `module_init()`:
    -   Validates kernel version
    -   Initializes device
    -   Stores start time
-   `read()`:
    -   Marks read as completed
    -   Sends message to user
-   `write()`:
    -   Stores username
    -   Checks time + order
-   `module_exit()`:
    -   Verifies:
        -   read happened
        -   write happened
        -   within time
    -   Prints result

* * * * *

 Time Handling
----------------

-   Time is passed as a module parameter
-   Converted to **jiffies** using:

time_limit_jiffies  =  time  *  HZ;

-   Checked using:

time_after(jiffies, start_time  +  time_limit_jiffies)

* * * * *

 Notes
--------

-   Always remove module before recompiling:

sudo rmmod mymodule

-   Use `Ctrl + C` (not `Ctrl + Z`) to stop `cat`

* * * * *

 Author
---------

-   Name: Henna H Kabeer
-   Course: DBMS
* * * * *

 Conclusion
-------------

This project demonstrates:

-   Linux kernel module programming
-   Character device creation
-   User-kernel interaction
-   Time-based validation logic
