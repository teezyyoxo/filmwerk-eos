// The simulator and film viewer share this English and Thai catalogue.

const STR = {
  en: {
    'nav.films': "Film stocks",
    'nav.cameras': "60D guide",
    'nav.faq': "FAQ",
    'nav.credits': "Credits",
    'nav.download': "Releases",
    'hero.label': "Simulator",
    'hero.title': "Analog soul.<br>Digital precision.",
    'hero.lede': "Try FilmwërkEOS in your browser. Use the camera buttons or your keyboard to shoot and develop a roll.",
    'cam.loading': "Loading the film OS…",
    'st.boot': "Starting…",
    'cam.dial': "dial",
    'picker.label': "Camera",
    'g.keys': "Keyboard",
    'k.shutter': "shutter (hold for half-press)",
    'k.dial': "dial presses",
    'k.wheel': "turn the dial",
    'k.home': "FilmwërkEOS home",
    'g.load.t': "Load a roll",
    'g.load.d': "Use ← → to browse the shelf. Press SET or Enter to load a film.",
    'g.shoot.t': "Shoot the roll",
    'g.shoot.d': "Press the shutter or Space. The counter tracks your frames.",
    'g.develop.t': "Develop it",
    'g.develop.d': "At the end of the roll, press SET to develop your pictures.",
    'g.prints.t': "See the prints",
    'g.prints.d': "Press PLAY or P to see the contact sheet and each print.",
    'films.t': "68 films, on four shelves",
    'films.d': "Compare colour, grain and halation across 68 stocks, all developed from the same RAW photograph.",
    'films.loading': "Loading the films…",
    'films.credit': "Film looks include colour tables by <a href=\"https://patdavid.net\">Pat David</a> and <a href=\"https://github.com/andreavolpato/spektrafilm\">spektrafilm by Andrea Volpato</a>. The adapted tables are licensed under <a href=\"https://creativecommons.org/licenses/by-sa/4.0/\">CC BY-SA 4.0</a>.",
    'get.t': "On your EOS 60D",
    'get.d': "The FilmwërkEOS camera release is for the Canon EOS 60D running firmware 1.1.1. The other bodies in the simulator let you explore different controls.",
    'get.btn': "Latest release",
    'get.guide': "60D guide",
    'in.1': "Check the model and firmware version in Canon’s menu.",
    'in.2': "Read the release notes and back up your card before making changes.",
    'in.3': "Keep the boot file, symbols and module from the same release together.",
    'faq.t': "Questions",
    'faq.1.q': "What happens to my photos when I reload?",
    'faq.1.a': "The browser gives you a temporary memory card. Reloading the page or changing cameras clears its pictures, settings and pins.",
    'faq.2.q': "Where do the pictures come from?",
    'faq.2.a': "The simulator uses sample scenes to generate a virtual RAW file for each shot. Press LV on the 60D to see the scene. The film look appears when you develop the roll.",
    'faq.3.q': "How close is this to a real camera?",
    'faq.3.a': "The menus and darkroom run camera code compiled for the browser. The browser simulates the shutter and memory card. Startup, hardware timing and display behavior still need a physical camera.",
    'faq.4.q': "Can I shoot JPEG on the 60D?",
    'faq.4.a': "Choose RAW or RAW+JPEG. The darkroom uses the RAW file to develop each print.",
    'faq.5.q': "Is there a desktop darkroom?",
    'faq.5.a': "HNGSeries also makes <a class=\"link\" href=\"https://github.com/HNGSeries/Darkrooms-app\">Darkrooms</a>, a separate desktop application for developing rolls from a camera card.",
    'foot.by': "Created by @teezyyoxo",
    'foot.project': "Project",
    'foot.releases': "Releases",
    'foot.source': "Simulator source",
    'foot.changes': "Changelog",
    'foot.origin': "Based on M-Film by HNGSeries",
    'foot.licenses': "Licenses",
    'foot.notices': "Third-party notices",
    'foot.independent': "FilmwërkEOS is an independent project. Canon does not sponsor or endorse it.",
    'g.60d.load': "Browse with ← → and press SET to load. For Digital, press Delete, then INFO and open Film mode.",
    'g.60d.shoot': 'Press Space to shoot. Digital keeps your film and starts a new batch after 36 shots.',
    'g.60d.develop': 'In Digital, press Delete and open the loaded film. Other modes prompt you at the end of a roll.',
    'st.batch': (id, n) => `Batch ${id} · ${n}/∞ · Delete for Home`,
    'st.nextBatch': (id, n) => `Batch ${id} · ${n}/∞ · Next shot starts a new batch`,
    'st.menu': 'Choose a film on the shelf',
    'st.open': 'Half-press the shutter to go back',
    'st.noroll': 'Load a roll first',
    'st.roll': (n, of) => `LiveView · frame ${n} of ${of}`,
    'st.wind': 'Press SET to wind on',
    'st.plate': (n, of) => `Viewfinder · frame ${n} of ${of} · LV for LiveView`,
    'st.finished': 'Roll finished · Press SET to develop',
    'st.developing': 'Developing in the camera…',
    'st.developed': 'Developed · Press PLAY for prints',
    'st.crash': 'The camera stopped. Reload the page to start again.',
    'st.nowasm': 'This browser can\'t run the camera (it needs WebAssembly). Try a newer one.',
    'films.open': 'See it larger',
    'films.none': 'Open the film catalogue on GitHub',
    'films.state': (n, measured, style, impression, own) =>
      (measured.length ? `${measured.length} of the ${n} film stocks ${measured.length === 1 ? 'is' : 'are'} measured against the real film: ${measured.join(', ')}. `
        : `None of the ${n} film stocks is measured against the real film yet. `) +
      `${style} are in the style of their film, ${impression} are impressions of infrared film, and ${own.join(', ')} is an original stock by HNGSeries. ` +
      '<a class="link" href="https://github.com/teezyyoxo/filmwerk-eos/blob/main/docs/paired-shot.md">How a film stock becomes measured →</a>',
    'shelf.Colour negative': 'Colour negative', 'shelf.Slide and cross-processed': 'Slide and cross-processed',
    'shelf.Black and white': 'Black and white', 'shelf.Cinema': 'Cinema',
  },
  th: {
    'nav.films': "คลังฟิล์ม",
    'nav.cameras': "คู่มือ 60D",
    'nav.faq': "คำถาม",
    'nav.credits': "เครดิต",
    'nav.download': "ดาวน์โหลด",
    'hero.label': "กล้องจำลอง",
    'hero.title': "จิตวิญญาณแอนะล็อก<br>ความแม่นยำแบบดิจิทัล",
    'hero.lede': "ลองใช้ FilmwërkEOS ในเบราว์เซอร์ ใช้ปุ่มบนตัวกล้องหรือแป้นพิมพ์เพื่อถ่ายและล้างฟิล์ม",
    'cam.loading': "กำลังโหลด film OS…",
    'st.boot': "กำลังเปิดกล้อง…",
    'cam.dial': "แป้นหมุน",
    'picker.label': "กล้อง",
    'g.keys': "ปุ่มบนคีย์บอร์ด",
    'k.shutter': "ชัตเตอร์ (กดค้าง: แตะครึ่งทาง)",
    'k.dial': "กดขอบแป้น",
    'k.wheel': "หมุนแป้น",
    'k.home': "ปุ่มลบ: หน้า Home ของ FilmwërkEOS",
    'g.load.t': "ใส่ฟิล์ม",
    'g.load.d': "หมุนแป้น (หรือ ← →) ไปตามชั้นวาง กด SET เพื่อใส่ม้วน เลือก 12 รูปจะเร็วสุด",
    'g.shoot.t': "ถ่ายให้หมดม้วน",
    'g.shoot.d': "กดชัตเตอร์ด้านบน (หรือ Space) ถ่ายแล้วไม่มีภาพขึ้นจอ เหมือนกล้องฟิล์ม",
    'g.develop.t': "ล้างฟิล์ม",
    'g.develop.d': "ถ่ายครบม้วนแล้วกล้องจะถาม เลือกล้างฟิล์ม แล้วดูห้องมืดทำงาน",
    'g.prints.t': "ดูรูปที่ล้างแล้ว",
    'g.prints.d': "กด PLAY เพื่อดู contact sheet และรูปทีละใบ",
    'films.t': "ฟิล์ม 68 แบบ บนชั้นวาง 4 ชั้น",
    'films.d': "เปรียบเทียบสี เกรน และแสงฟุ้งของฟิล์มทั้ง 68 แบบจากภาพ RAW เดียวกัน",
    'films.loading': "กำลังโหลดฟิล์ม…",
    'films.credit': "โทนฟิล์มส่วนหนึ่งใช้ตารางสีของ <a href=\"https://patdavid.net\">Pat David</a> และ <a href=\"https://github.com/andreavolpato/spektrafilm\">spektrafilm โดย Andrea Volpato</a> ตารางที่ดัดแปลงเผยแพร่ภายใต้สัญญาอนุญาต <a href=\"https://creativecommons.org/licenses/by-sa/4.0/\">CC BY-SA 4.0</a>",
    'get.t': "ใช้กับ EOS 60D ของคุณ",
    'get.d': "FilmwërkEOS สำหรับกล้องจริงรองรับ Canon EOS 60D เฟิร์มแวร์ 1.1.1 ส่วนกล้องรุ่นอื่นในตัวจำลองใช้สำหรับทดลองปุ่มควบคุมแบบต่าง ๆ",
    'get.btn': "รุ่นล่าสุด",
    'get.guide': "คู่มือ 60D",
    'in.1': "ตรวจสอบรุ่นกล้องและเวอร์ชันเฟิร์มแวร์ในเมนู Canon",
    'in.2': "อ่านบันทึกประจำรุ่นและสำรองข้อมูลในการ์ดก่อนทำการเปลี่ยนแปลง",
    'in.3': "ใช้ไฟล์บูต ไฟล์สัญลักษณ์ และโมดูลจากรุ่นเดียวกันเสมอ",
    'faq.t': "คำถามที่พบบ่อย",
    'faq.1.q': "เมื่อโหลดหน้าเว็บใหม่ ภาพจะหายไหม",
    'faq.1.a': "เบราว์เซอร์ใช้การ์ดหน่วยความจำชั่วคราว การโหลดหน้าเว็บใหม่หรือเปลี่ยนรุ่นกล้องจะล้างภาพ การตั้งค่า และรายการที่ปักหมุด",
    'faq.2.q': "ภาพถ่ายมาจากไหน",
    'faq.2.a': "ตัวจำลองใช้ฉากตัวอย่างสร้างไฟล์ RAW จำลองทุกครั้งที่ถ่าย กด LV บน 60D เพื่อดูฉาก เมื่อคุณล้างฟิล์มจึงจะเห็นสีสันของฟิล์มที่เลือก",
    'faq.3.q': "ตัวจำลองเหมือนกล้องจริงแค่ไหน",
    'faq.3.a': "เมนูและห้องมืดใช้โค้ดจากกล้องที่คอมไพล์เพื่อทำงานในเบราว์เซอร์ ส่วนชัตเตอร์และการ์ดหน่วยความจำเป็นแบบจำลอง การเริ่มทำงาน จังหวะการทำงานของอุปกรณ์ และการแสดงผลยังต้องทดสอบกับกล้องจริง",
    'faq.4.q': "ถ่าย JPEG ด้วย 60D ได้ไหม",
    'faq.4.a': "เลือก RAW หรือ RAW+JPEG ห้องมืดใช้ไฟล์ RAW ในการล้างภาพแต่ละภาพ",
    'faq.5.q': "มีห้องมืดสำหรับคอมพิวเตอร์ไหม",
    'faq.5.a': "HNGSeries ยังพัฒนา <a class=\"link\" href=\"https://github.com/HNGSeries/Darkrooms-app\">Darkrooms</a> แอปแยกสำหรับล้างฟิล์มจากการ์ดกล้องบนคอมพิวเตอร์",
    'foot.by': "สร้างโดย @teezyyoxo",
    'foot.project': "โครงการ",
    'foot.releases': "รุ่นที่เผยแพร่",
    'foot.source': "ซอร์สโค้ดตัวจำลอง",
    'foot.changes': "บันทึกการเปลี่ยนแปลง",
    'foot.origin': "ต่อยอดจาก M-Film โดย HNGSeries",
    'foot.licenses': "สัญญาอนุญาต",
    'foot.notices': "ประกาศของบุคคลที่สาม",
    'foot.independent': "FilmwërkEOS เป็นโครงการอิสระที่ไม่ได้รับการสนับสนุนหรือรับรองโดย Canon",
    'g.60d.load': "เลือกฟิล์มด้วย ← → แล้วกด SET หากต้องการใช้โหมด Digital กด Delete ตามด้วย INFO แล้วเลือก Film mode",
    'g.60d.shoot': 'กด Space เพื่อถ่ายภาพ โหมด Digital จะเริ่มชุดใหม่ด้วยฟิล์มเดิมเมื่อถ่ายครบ 36 ภาพ',
    'g.60d.develop': 'ในโหมด Digital กด Delete แล้วเลือกฟิล์มที่ใช้อยู่เพื่อล้างก่อนครบชุด โหมดอื่นจะถามเมื่อหมดม้วน',
    'st.batch': (id, n) => `ชุด ${id} · ${n}/∞ · กด Delete เพื่อกลับหน้าแรก`,
    'st.nextBatch': (id, n) => `ชุด ${id} · ${n}/∞ · ภาพถัดไปจะเริ่มชุดใหม่`,
    'st.menu': 'FilmwërkEOS เปิดอยู่: เลือกฟิล์ม',
    'st.open': 'FilmwërkEOS เปิดอยู่: แตะชัตเตอร์ครึ่งทางเพื่อกลับไปถ่าย',
    'st.noroll': 'ยังไม่มีฟิล์มในกล้อง ใส่ม้วนก่อน',
    'st.roll': (n, of) => `LiveView · รูปที่ ${n} จาก ${of}`,
    'st.wind': 'กด SET เพื่อขึ้นฟิล์ม',
    'st.plate': (n, of) => `ช่องมองภาพ · รูปที่ ${n} จาก ${of} · กด LV เพื่อเปิด LiveView`,
    'st.finished': 'ฟิล์มหมดม้วนแล้ว กด SET เพื่อล้าง',
    'st.developing': 'กำลังล้างฟิล์มในกล้อง…',
    'st.developed': 'ล้างเสร็จแล้ว กด PLAY เพื่อดูรูป',
    'st.crash': 'กล้องหยุดทำงาน รีโหลดหน้าเพื่อเริ่มใหม่',
    'st.nowasm': 'เบราว์เซอร์นี้รันกล้องไม่ได้ (ต้องรองรับ WebAssembly) ลองเบราว์เซอร์ที่ใหม่กว่า',
    'films.open': 'ดูภาพใหญ่',
    'films.none': 'เปิดคลังฟิล์มบน GitHub',
    'films.state': (n, measured, style, impression, own) =>
      (measured.length ? `มี film stock ${measured.length} แบบจาก ${n} แบบที่วัดเทียบกับฟิล์มจริงแล้ว: ${measured.join(', ')} `
        : `ยังไม่มี film stock ใดใน ${n} แบบที่วัดเทียบกับฟิล์มจริงแล้ว `) +
      `${style} แบบเป็นลุคในสไตล์ของฟิล์มนั้น ${impression} แบบเป็นภาพจำลองความรู้สึกของฟิล์มอินฟราเรด และ ${own.join(', ')} เป็นลุคต้นฉบับของ HNGSeries ` +
      '<a class="link" href="https://github.com/teezyyoxo/filmwerk-eos/blob/main/docs/paired-shot.th.md">วิธีที่ film stock จะนับว่าวัดแล้ว →</a>',
    'shelf.Colour negative': 'สีเนกาทีฟ', 'shelf.Slide and cross-processed': 'สไลด์และ cross-process',
    'shelf.Black and white': 'ขาวดำ', 'shelf.Cinema': 'ฟิล์มภาพยนตร์',
  },
};

let lang = (() => {
  try { const s = localStorage.getItem('mfilm.lang'); if (s) return s; } catch {}
  return /^th\b/i.test(navigator.language) ? 'th' : 'en';
})();

export const currentLang = () => lang;

// more strings, from a page of its own (install.js)
export function addStrings(o) { for (const l in o) Object.assign(STR[l], o[l]); }

export function T(id, ...args) {
  const v = STR[lang][id] ?? STR.en[id] ?? id;
  return typeof v === 'function' ? v(...args) : v;
}

export function applyLang() {
  document.documentElement.lang = lang;
  for (const el of document.querySelectorAll('[data-i18n]')) {
    const v = STR[lang][el.dataset.i18n];
    if (typeof v === 'string') el.innerHTML = v;
  }
  for (const el of document.querySelectorAll('[data-i18n-label]')) el.label = T(el.dataset.i18nLabel);
  const b = document.querySelector('.lang');
  if (b) b.textContent = lang === 'th' ? 'EN' : 'TH';
}

export function toggleLang() {
  lang = lang === 'th' ? 'en' : 'th';
  try { localStorage.setItem('mfilm.lang', lang); } catch {}
  applyLang();
  document.dispatchEvent(new Event('mfilm:lang'));
}
