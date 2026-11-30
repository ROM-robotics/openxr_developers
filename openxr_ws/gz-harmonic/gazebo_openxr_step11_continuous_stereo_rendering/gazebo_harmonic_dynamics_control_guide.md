# Gazebo Harmonic: VR Command to Dynamics Movement via `gz-transport` (Without ROS)

Gazebo Harmonic (`gz sim`) မှာ ROS မသုံးဘဲ VR ဘက်က command ပို့ပြီး **`gz-transport`** (`ign topic` ၏ Gazebo Harmonic ဗားရှင်းဖြစ်သော `gz topic` / `gz::transport` / `gz.transport13`) နည်းလမ်းနဲ့ **physics dynamics** (mass, inertia, friction, collision) အတိုင်း object တစ်ခုကို ရွှေ့နိုင်ပါတယ်။

---

## ၁။ Color Mermaid Diagram (VR → Relay → `gz-transport` → Gazebo Harmonic Dynamics)

```mermaid
flowchart LR
    subgraph VR_SIDE["VR Side (Input & Sender)"]
        direction TB
        A["VR Controller / Hand / Stick"]
        B["UDP / WebSocket Sender<br/>(Force / Target Delta)"]
        A --> B
    end

    subgraph RELAY_SIDE["Host Relay (Bridge & Safety)"]
        direction TB
        C["UDP / WS Receiver"]
        D["Deadzone + Clamp + Watchdog<br/>(Zero on Timeout)"]
        E["gz-transport Publisher<br/>(/vr/cmd_force)"]
        C --> D --> E
    end

    subgraph GZ_SIDE["Gazebo Harmonic (Dynamics Loop)"]
        direction TB
        F["System Plugin Subscriber<br/>(gz::transport::Node)"]
        G["PreUpdate()<br/>(!paused & fresh cmd)"]
        H["Link::AddWorldForce()<br/>/ AddWorldTorque()"]
        I["Physics Solver<br/>(Mass, Inertia, Collision)"]
        J["PostUpdate() / Render"]
        F --> G --> H --> I --> J
    end

    B -->|"Low-latency packet"| C
    E -->|"gz-transport topic"| F
    J -.->|"Optional telemetry"| B

    style VR_SIDE fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#0d47a1
    style RELAY_SIDE fill:#fff8e1,stroke:#ef6c00,stroke-width:2px,color:#e65100
    style GZ_SIDE fill:#e8f5e9,stroke:#2e7d32,stroke-width:2px,color:#1b5e20

    style A fill:#bbdefb,stroke:#1976d2,stroke-width:1.5px,color:#000
    style B fill:#90caf9,stroke:#1976d2,stroke-width:1.5px,color:#000
    style C fill:#ffe082,stroke:#f57c00,stroke-width:1.5px,color:#000
    style D fill:#ffcc80,stroke:#ef6c00,stroke-width:1.5px,color:#000
    style E fill:#ffb74d,stroke:#e65100,stroke-width:1.5px,color:#000
    style F fill:#c8e6c9,stroke:#388e3c,stroke-width:1.5px,color:#000
    style G fill:#a5d6a7,stroke:#388e3c,stroke-width:1.5px,color:#000
    style H fill:#81c784,stroke:#2e7d32,stroke-width:1.5px,color:#000
    style I fill:#66bb6a,stroke:#1b5e20,stroke-width:1.5px,color:#000
    style J fill:#a5d6a7,stroke:#388e3c,stroke-width:1.5px,color:#000
```

* **အပြာရောင်ပိုင်း:** VR ဘက်က input (stick / trigger / hand / ray) ကို ဖတ်ပြီး UDP သို့မဟုတ် WebSocket နဲ့ host PC ဆီ ပို့တဲ့ အပိုင်း။
* **လိမ္မော်ရောင်ပိုင်း:** Host PC ပေါ်က relay script/service က deadzone, clamp, watchdog timeout စစ်ပြီး `/vr/cmd_force` topic ဆီ `gz-transport` နဲ့ publish လုပ်တဲ့ အပိုင်း။
* **အစိမ်းရောင်ပိုင်း:** Gazebo Harmonic plugin ရဲ့ `PreUpdate()` ထဲမှာ `AddWorldForce()` / `AddWorldTorque()` သက်ရောက်စေပြီး physics engine က dynamics အတိုင်း တွက်ချက်တဲ့ အပိုင်း။

---

## ၂။ လုပ်ဆောင်ရန် အကြံပြုချက်များ (Actionable Recommendations)

1. **Loopback / Low-Latency Transport နဲ့ စတင်ပါ:** VR app ကနေ host PC ဆီ UDP packet ပို့ပြီး Python/C++ relay ကနေ `/vr/cmd_force` topic ဆီ publish လုပ်တဲ့ minimum vertical slice ကို အရင် တည်ဆောက်ပါ။
2. **Force / Wrench Command နဲ့ စမ်းသပ်ပါ:** Pose ကို ခုန်ပြောင်းမယ့်အစား `AddWorldForce()` / `AddWorldTorque()` (သို့မဟုတ် spring-damper force) နဲ့ စမ်းသပ်ပြီး object က mass, friction, collision အတိုင်း ရွေ့မရွေ့ စစ်ပါ။
3. **Watchdog Timeout ထည့်ပါ:** VR connection ပြတ်သွားတာ သို့မဟုတ် packet ရပ်သွားတာ (ဥပမာ 100–200 ms ကျော်) ဖြစ်ရင် force ကို `0` ပြန်ချမယ့် safety logic ကို relay သို့မဟုတ် plugin ထဲ ထည့်ထားပါ။
4. **CLI နဲ့ Layer တစ်ခုချင်း စစ်ဆေးပါ:**
   * Relay အထိ ရောက်မရောက် socket/print log နဲ့ စစ်ပါ။
   * `gz topic -l` နဲ့ `gz topic -e -t /vr/cmd_force` သုံးပြီး `gz-transport` message အမှန်တကယ် ထွက်မထွက် အတည်ပြုပါ။

---

## ၃။ ဖြစ်လာနိုင်ခြေများ (Possible Scenarios & Outcomes)

* **ချောမွေ့စွာ Dynamics ရွေ့လျားခြင်း (Best Case):** Latency နည်းပြီး force clamp/deadzone မှန်ကန်တဲ့အခါ VR input အတိုင်း object က inertia နဲ့ collision ကို ထိန်းသိမ်းပြီး သဘာဝကျကျ ရွေ့လျားပါမယ်။
* **Object ခုန်ထွက်ခြင်း သို့မဟုတ် မတည်ငြိမ်ခြင်း (Physics Instability):** Force တန်ဖိုး ကြီးလွန်းတာ၊ physics step size ကြီးလွန်းတာ သို့မဟုတ် `set_pose` နဲ့ ရောသုံးတာ ဖြစ်ရင် object လွင့်ထွက်တာ၊ ခုန်တာ၊ jitter ဖြစ်တာမျိုး ကြုံရနိုင်ပါတယ်။
* **Command ရပ်သွားသော်လည်း ဆက်ရွေ့နေခြင်း (Stale / Impulse Behavior):** VR controller ကို zero ပြန်မပို့ဘဲ last value ပဲ ကျန်နေရင် သို့မဟုတ် timeout မပါရင် object က တွန်းအား ဆက်ခံရပြီး ဆက်ရွေ့နေနိုင်ပါတယ်။
* **Network / Stream Delay ကြောင့် Overshoot ဖြစ်ခြင်း:** VR ဘက်က မြင်ရတဲ့ visual feedback နဲ့ physics command ကြား delay များရင် target နေရာကို ကျော်လွန်ပြီး ချိန်ရခက်တာမျိုး ဖြစ်တတ်ပါတယ်။

---

## ၄။ သတိပြုရမယ့် အချက်များ (Key Precautions)

* **Gazebo Harmonic Command Name:** `ign topic` အစား `gz topic` နဲ့ `gz-transport` API တွေကို သုံးရပါမယ်။
* **`<static>true</static>` နဲ့ `<inertial>` စစ်ပါ:** Dynamic object မှာ `<static>true</static>` ဖြစ်နေရင် force သက်ရောက်မှာ မဟုတ်ဘဲ၊ `<inertial>` / `<collision>` မပြည့်စုံရင် simulation ထူးဆန်းနိုင်ပါတယ်။
* **Paused State ကို စစ်ပါ:** `PreUpdate()` ထဲမှာ `_info.paused` ကို စစ်ပြီး pause လုပ်ထားချိန် force မထည့်မိအောင် ထိန်းပါ။
* **Coordinate Frame ကိုက်ညီမှု:** VR controller coordinate frame နဲ့ Gazebo world/link coordinate frame ကြား axis mapping ($X, Y, Z$ sign နဲ့ direction) ကို ရှင်းရှင်းလင်းလင်း ညှိထားပါ။