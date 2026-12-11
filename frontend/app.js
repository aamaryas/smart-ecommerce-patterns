let catalog = [];
const cart = {};
let currentUser = null;

const authPanelEl = document.getElementById("auth-panel");
const authUserBarEl = document.getElementById("auth-user-bar");
const authUserLabelEl = document.getElementById("auth-user-label");
const openAuthBtn = document.getElementById("open-auth-btn");
const logoutBtn = document.getElementById("logout-btn");

const tabRegisterBtn = document.getElementById("tab-register");
const tabLoginBtn = document.getElementById("tab-login");
const registerForm = document.getElementById("register-form");
const loginForm = document.getElementById("login-form");
const authErrorEl = document.getElementById("auth-error");

const productListEl = document.getElementById("product-list");
const cartSubtotalEl = document.getElementById("cart-subtotal");
const summarySubtotalEl = document.getElementById("summary-subtotal");
const summaryAddonsEl = document.getElementById("summary-addons");
const estimatedTotalEl = document.getElementById("estimated-total");
const errorMsgEl = document.getElementById("error-msg");

const addonExpressEl = document.getElementById("addon-express");
const addonGiftEl = document.getElementById("addon-gift");
const addonInsuranceEl = document.getElementById("addon-insurance");
const paymentRadios = document.querySelectorAll('input[name="paymentMethod"]');
const checkoutBtn = document.getElementById("checkout-btn");

const ordersEmptyEl = document.getElementById("orders-empty");
const ordersListEl = document.getElementById("orders-list");
const refreshOrdersBtn = document.getElementById("refresh-orders-btn");

function formatEgp(value) {
    return `${Number(value).toFixed(2)} EGP`;
}

function showAuthError(msg) {
    authErrorEl.hidden = !msg;
    authErrorEl.textContent = msg || "";
}

function showCheckoutError(msg) {
    errorMsgEl.hidden = !msg;
    errorMsgEl.textContent = msg || "";
}

function loadSession() {
    try {
        const raw = localStorage.getItem("novatech_user");
        currentUser = raw ? JSON.parse(raw) : null;
    } catch {
        currentUser = null;
    }
    if (currentUser && currentUser.role === "admin") {
        window.location.href = "/admin.html";
        return;
    }
    renderAuthState();
}

function saveSession(user) {
    currentUser = user;
    if (user) {
        localStorage.setItem("novatech_user", JSON.stringify(user));
        if (user.role === "admin") {
            window.location.href = "/admin.html";
            return;
        }
    } else {
        localStorage.removeItem("novatech_user");
    }
    renderAuthState();
}

function renderAuthState() {
    if (currentUser) {
        authUserBarEl.hidden = false;
        authUserLabelEl.textContent = `${currentUser.name} (${currentUser.email})`;
        openAuthBtn.hidden = true;
        authPanelEl.hidden = true;
        loadMyOrders();
    } else {
        authUserBarEl.hidden = true;
        openAuthBtn.hidden = false;
        authPanelEl.hidden = false;
        ordersListEl.hidden = true;
        ordersEmptyEl.hidden = false;
    }
}

function updateSelectionHighlights() {
    [addonExpressEl, addonGiftEl, addonInsuranceEl].forEach((checkbox) => {
        const row = checkbox.closest(".option-row");
        if (row) row.classList.toggle("is-active", checkbox.checked);
    });
    paymentRadios.forEach((radio) => {
        const row = radio.closest(".option-row");
        if (row) row.classList.toggle("is-active", radio.checked);
    });
}

function updateTotals() {
    let subtotal = 0;
    for (const product of catalog) {
        subtotal += product.price * (cart[product.id] || 0);
    }
    let addonsTotal = 0;
    if (subtotal > 0) {
        if (addonExpressEl.checked) addonsTotal += 50;
        if (addonGiftEl.checked) addonsTotal += 30;
        if (addonInsuranceEl.checked) addonsTotal += 25;
    }
    cartSubtotalEl.textContent = formatEgp(subtotal);
    summarySubtotalEl.textContent = formatEgp(subtotal);
    summaryAddonsEl.textContent = formatEgp(addonsTotal);
    estimatedTotalEl.textContent = formatEgp(subtotal + addonsTotal);
}

function renderProducts() {
    productListEl.innerHTML = "";
    for (const product of catalog) {
        const qty = cart[product.id] || 0;

        const row = document.createElement("div");
        row.className = qty > 0 ? "product-item is-active" : "product-item";

        const info = document.createElement("div");
        info.className = "product-info";

        const name = document.createElement("span");
        name.className = "product-name";
        name.textContent = product.name;

        const price = document.createElement("span");
        price.className = "product-price num";
        price.textContent = formatEgp(product.price);

        info.appendChild(name);
        info.appendChild(price);

        const controls = document.createElement("div");
        controls.className = "qty-controls";

        const minusBtn = document.createElement("button");
        minusBtn.type = "button";
        minusBtn.className = "qty-btn";
        minusBtn.textContent = "-";
        minusBtn.addEventListener("click", () => {
            if ((cart[product.id] || 0) > 0) {
                cart[product.id] -= 1;
                renderProducts();
                updateTotals();
            }
        });

        const qtyVal = document.createElement("span");
        qtyVal.className = "qty-val num";
        qtyVal.textContent = String(qty);

        const plusBtn = document.createElement("button");
        plusBtn.type = "button";
        plusBtn.className = "qty-btn";
        plusBtn.textContent = "+";
        plusBtn.addEventListener("click", () => {
            cart[product.id] = (cart[product.id] || 0) + 1;
            showCheckoutError("");
            renderProducts();
            updateTotals();
        });

        controls.appendChild(minusBtn);
        controls.appendChild(qtyVal);
        controls.appendChild(plusBtn);

        row.appendChild(info);
        row.appendChild(controls);
        productListEl.appendChild(row);
    }
}

function buildStepper(status) {
    const steps = ["Placed", "Shipped", "Delivered"];
    const activeIdx = steps.indexOf(status);
    const ol = document.createElement("ol");
    ol.className = "order-stepper";

    steps.forEach((stepName, idx) => {
        const li = document.createElement("li");
        li.className = "stepper-step";
        if (idx < activeIdx) li.classList.add("is-complete");
        else if (idx === activeIdx) li.classList.add("is-current");
        li.textContent = stepName;
        ol.appendChild(li);
    });
    return ol;
}

function renderOrders(orders) {
    if (!orders || orders.length === 0) {
        ordersListEl.hidden = true;
        ordersEmptyEl.hidden = false;
        return;
    }

    ordersEmptyEl.hidden = true;
    ordersListEl.hidden = false;
    ordersListEl.innerHTML = "";

    for (const order of [...orders].reverse()) {
        const card = document.createElement("div");
        card.className = "order-card";

        const head = document.createElement("div");
        head.className = "order-card-head";

        const idEl = document.createElement("strong");
        idEl.className = "mono";
        idEl.textContent = order.orderId;

        const badge = document.createElement("span");
        badge.className = "status-tag";
        badge.textContent = order.status;

        head.appendChild(idEl);
        head.appendChild(badge);
        card.appendChild(head);
        card.appendChild(buildStepper(order.status));

        const desc = document.createElement("p");
        desc.className = "small-text";
        desc.textContent = order.description;
        card.appendChild(desc);

        const totalRow = document.createElement("div");
        totalRow.className = "receipt-row";
        const totalLabel = document.createElement("span");
        totalLabel.className = "muted";
        totalLabel.textContent = "Total Charged";
        const totalVal = document.createElement("strong");
        totalVal.className = "num";
        totalVal.textContent = formatEgp(order.totalCost);
        totalRow.appendChild(totalLabel);
        totalRow.appendChild(totalVal);
        card.appendChild(totalRow);

        const payEl = document.createElement("p");
        payEl.className = "small-text muted";
        payEl.textContent = order.paymentResult;
        card.appendChild(payEl);

        const emailNote = document.createElement("p");
        emailNote.className = "email-note";
        emailNote.textContent = `Confirmation sent to ${order.customerEmail} (Status: ${order.status}).`;
        card.appendChild(emailNote);

        ordersListEl.appendChild(card);
    }
}

async function loadProducts() {
    try {
        const res = await fetch("/api/products");
        catalog = await res.json();
        renderProducts();
        updateTotals();
    } catch {
        productListEl.innerHTML = '<p class="error-msg">Unable to load products.</p>';
    }
}

async function loadMyOrders() {
    if (!currentUser) return;
    try {
        const res = await fetch(`/api/orders?email=${encodeURIComponent(currentUser.email)}`);
        const data = await res.json();
        renderOrders(data);
    } catch {
        // Ignore transient network errors on refresh
    }
}

async function handleRegister(e) {
    e.preventDefault();
    showAuthError("");
    const name = document.getElementById("reg-name").value.trim();
    const email = document.getElementById("reg-email").value.trim();
    const password = document.getElementById("reg-password").value;

    try {
        const res = await fetch("/api/register", {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ name, email, password })
        });
        const data = await res.json();
        if (!res.ok) {
            showAuthError(data.error || "Registration failed.");
            return;
        }
        saveSession(data);
    } catch {
        showAuthError("Network error during registration.");
    }
}

async function handleLogin(e) {
    e.preventDefault();
    showAuthError("");
    const email = document.getElementById("login-email").value.trim();
    const password = document.getElementById("login-password").value;

    try {
        const res = await fetch("/api/login", {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ email, password })
        });
        const data = await res.json();
        if (!res.ok) {
            showAuthError(data.error || "Sign in failed.");
            return;
        }
        saveSession(data);
    } catch {
        showAuthError("Network error during sign in.");
    }
}

async function handleCheckout() {
    showCheckoutError("");
    if (!currentUser) {
        showCheckoutError("Please sign in or register an account before placing an order.");
        authPanelEl.hidden = false;
        return;
    }

    const items = Object.entries(cart)
        .filter(([, qty]) => qty > 0)
        .map(([id, quantity]) => ({ id: Number(id), quantity }));

    if (items.length === 0) {
        showCheckoutError("Please add at least one product to your cart.");
        return;
    }

    const paymentInput = document.querySelector('input[name="paymentMethod"]:checked');
    const payload = {
        customerName: currentUser.name,
        customerEmail: currentUser.email,
        items,
        addons: {
            expressShipping: addonExpressEl.checked,
            giftWrap: addonGiftEl.checked,
            insurance: addonInsuranceEl.checked
        },
        paymentMethod: paymentInput ? paymentInput.value : "credit_card"
    };

    try {
        const res = await fetch("/api/checkout", {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify(payload)
        });
        const data = await res.json();
        if (!res.ok) {
            showCheckoutError(data.error || "Checkout failed.");
            return;
        }

        for (const key of Object.keys(cart)) delete cart[key];
        addonExpressEl.checked = false;
        addonGiftEl.checked = false;
        addonInsuranceEl.checked = false;
        renderProducts();
        updateTotals();
        updateSelectionHighlights();
        await loadMyOrders();
    } catch {
        showCheckoutError("Network error while placing order.");
    }
}

tabRegisterBtn.addEventListener("click", () => {
    tabRegisterBtn.classList.add("is-active");
    tabLoginBtn.classList.remove("is-active");
    registerForm.hidden = false;
    loginForm.hidden = true;
    showAuthError("");
});

tabLoginBtn.addEventListener("click", () => {
    tabLoginBtn.classList.add("is-active");
    tabRegisterBtn.classList.remove("is-active");
    loginForm.hidden = false;
    registerForm.hidden = true;
    showAuthError("");
});

openAuthBtn.addEventListener("click", () => {
    authPanelEl.hidden = !authPanelEl.hidden;
});

logoutBtn.addEventListener("click", () => saveSession(null));
registerForm.addEventListener("submit", handleRegister);
loginForm.addEventListener("submit", handleLogin);

[addonExpressEl, addonGiftEl, addonInsuranceEl].forEach((cb) => {
    cb.addEventListener("change", () => {
        updateTotals();
        updateSelectionHighlights();
    });
});
paymentRadios.forEach((r) => r.addEventListener("change", updateSelectionHighlights));

checkoutBtn.addEventListener("click", handleCheckout);
refreshOrdersBtn.addEventListener("click", loadMyOrders);

updateSelectionHighlights();
loadSession();
loadProducts();
