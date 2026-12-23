// Small, optional improvements. The pages work without this file.
(function () {
  "use strict";

  // Mobile menu.
  var toggle = document.querySelector(".nav-toggle");
  var nav = document.querySelector(".nav");
  if (toggle && nav) {
    var close = function () {
      nav.classList.remove("open");
      toggle.setAttribute("aria-expanded", "false");
    };
    toggle.addEventListener("click", function () {
      var open = nav.classList.toggle("open");
      toggle.setAttribute("aria-expanded", open ? "true" : "false");
    });
    nav.addEventListener("click", function (event) {
      if (event.target.closest("a")) {
        close();
      }
    });
    // Escape, or a tap on the page behind the menu, closes it again.
    document.addEventListener("keydown", function (event) {
      if (event.key === "Escape" && nav.classList.contains("open")) {
        close();
        toggle.focus();
      }
    });
    document.addEventListener("click", function (event) {
      if (nav.classList.contains("open") && !event.target.closest(".site-header")) {
        close();
      }
    });
  }

  // Copy a hash or command to the clipboard.
  document.querySelectorAll("[data-copy]").forEach(function (button) {
    button.addEventListener("click", function () {
      var text = button.getAttribute("data-copy");
      var label = button.textContent;
      var reset = function () {
        button.textContent = label;
        button.classList.remove("done", "failed");
      };
      var say = function (state, word) {
        button.textContent = word;
        button.classList.add(state);
        window.setTimeout(reset, 1600);
      };
      var done = function () { say("done", "Copied"); };
      var failed = function () { say("failed", "Press Ctrl+C"); };
      // Older browsers and plain http have no clipboard API, so keep a fallback.
      var legacyCopy = function () {
        var area = document.createElement("textarea");
        area.value = text;
        area.setAttribute("readonly", "");
        area.style.position = "fixed";
        area.style.opacity = "0";
        document.body.appendChild(area);
        area.select();
        var ok = false;
        try { ok = document.execCommand("copy"); } catch (error) { ok = false; }
        document.body.removeChild(area);
        return ok;
      };
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(text).then(done, function () {
          if (legacyCopy()) { done(); } else { failed(); }
        });
      } else if (legacyCopy()) {
        done();
      } else {
        failed();
      }
    });
  });

  // Fade sections in as they arrive. Without this file the page is simply visible.
  var items = document.querySelectorAll(".reveal");
  document.documentElement.classList.add("motion");
  if ("IntersectionObserver" in window && items.length) {
    var watcher = new IntersectionObserver(function (entries) {
      entries.forEach(function (entry) {
        if (entry.isIntersecting) {
          entry.target.classList.add("in");
          watcher.unobserve(entry.target);
        }
      });
    }, { rootMargin: "0px 0px -10% 0px", threshold: 0.08 });
    items.forEach(function (item) { watcher.observe(item); });
  } else {
    items.forEach(function (item) { item.classList.add("in"); });
  }

  // Year in the footer.
  document.querySelectorAll("[data-year]").forEach(function (node) {
    node.textContent = String(new Date().getFullYear());
  });
})();
