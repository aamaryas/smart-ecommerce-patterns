let adminUser = null;
try {
    const raw = localStorage.getItem("novatech_user");
    adminUser = raw ? JSON.parse(raw) : null;
} catch {
    adminUser = null;
}

if (!adminUser || adminUser.role !== "admin") {
    window.location.replace("/");
} else {
    const adminUserLabelEl = document.getElementById("admin-user-label");
    const metricOrdersEl = document.getElementById("metric-total-orders");
    const metricRevenueEl = document.getElementById("metric-total-revenue");
    const metricDeliveredEl = document.getElementById("metric-delivered-orders");
    const ordersBodyEl = document.getElementById("admin-orders-body");
    const adminLogEl = document.getElementById("admin-activity-log");
    const adminStatusMsgEl = document.getElementById("admin-status-msg");
    const adminRefreshBtn = document.getElementById("admin-refresh-btn");
    const adminLogoutBtn = document.getElementById("admin-logout-btn");
    const addProductForm = document.getElementById("add-product-form");
    const catalogBodyEl = document.getElementById("admin-catalog-body");
    const catalogStatusMsgEl = document.getElementById("catalog-status-msg");

    adminUserLabelEl.textContent = `${adminUser.name} (${adminUser.email})`;

    function formatEgp(value) {
        return `${Number(value).toFixed(2)} EGP`;
    }

    function formatPaymentLabel(method) {
        const labels = {
            credit_card: "Credit Card",
            vodafone_cash: "Vodafone Cash",
            cod: "Cash on Delivery",
            legacy_bank: "Bank Wire Transfer"
        };
        return labels[method] || method;
    }

    async function updateOrderStatus(orderId, newStatus) {
        adminStatusMsgEl.textContent = `Updating ${orderId} to ${newStatus}...`;
        try {
            const res = await fetch("/api/order/status", {
                method: "POST",
                headers: { "Content-Type": "application/json" },
                body: JSON.stringify({ orderId, status: newStatus })
            });
            if (!res.ok) {
                adminStatusMsgEl.textContent = `Failed to update ${orderId}.`;
                return;
            }
            adminStatusMsgEl.textContent = `Order ${orderId} updated to ${newStatus}.`;
            await loadAdminData();
        } catch {
            adminStatusMsgEl.textContent = "Network error updating status.";
        }
    }

    function renderAdminOrders(orders) {
        metricOrdersEl.textContent = String(orders.length);

        let revenue = 0;
        let deliveredCount = 0;
        for (const o of orders) {
            revenue += Number(o.totalCost || 0);
            if (o.status === "Delivered") deliveredCount += 1;
        }
        metricRevenueEl.textContent = formatEgp(revenue);
        metricDeliveredEl.textContent = String(deliveredCount);

        ordersBodyEl.innerHTML = "";
        if (orders.length === 0) {
            ordersBodyEl.innerHTML = '<tr><td colspan="7" class="muted center-cell">No customer orders yet.</td></tr>';
            return;
        }

        for (const order of [...orders].reverse()) {
            const tr = document.createElement("tr");

            const tdId = document.createElement("td");
            tdId.className = "mono";
            tdId.textContent = order.orderId;

            const tdCustomer = document.createElement("td");
            const nameDiv = document.createElement("div");
            nameDiv.textContent = order.customerName;
            const emailDiv = document.createElement("div");
            emailDiv.className = "muted small-text";
            emailDiv.textContent = order.customerEmail;
            tdCustomer.appendChild(nameDiv);
            tdCustomer.appendChild(emailDiv);

            const tdItems = document.createElement("td");
            tdItems.className = "small-text";
            tdItems.textContent = order.description;

            const tdTotal = document.createElement("td");
            tdTotal.className = "num";
            tdTotal.textContent = formatEgp(order.totalCost);

            const tdPay = document.createElement("td");
            tdPay.textContent = formatPaymentLabel(order.paymentMethod);

            const tdStatus = document.createElement("td");
            const badge = document.createElement("span");
            badge.className = "status-tag";
            badge.textContent = order.status;
            tdStatus.appendChild(badge);

            const tdActions = document.createElement("td");
            tdActions.className = "action-cell";

            const shipBtn = document.createElement("button");
            shipBtn.type = "button";
            shipBtn.className = "btn-secondary";
            shipBtn.textContent = "Mark Shipped";
            shipBtn.disabled = order.status === "Shipped" || order.status === "Delivered";
            shipBtn.addEventListener("click", () => updateOrderStatus(order.orderId, "Shipped"));

            const deliverBtn = document.createElement("button");
            deliverBtn.type = "button";
            deliverBtn.className = "btn-secondary";
            deliverBtn.textContent = "Mark Delivered";
            deliverBtn.disabled = order.status === "Delivered";
            deliverBtn.addEventListener("click", () => updateOrderStatus(order.orderId, "Delivered"));

            tdActions.appendChild(shipBtn);
            tdActions.appendChild(deliverBtn);

            tr.appendChild(tdId);
            tr.appendChild(tdCustomer);
            tr.appendChild(tdItems);
            tr.appendChild(tdTotal);
            tr.appendChild(tdPay);
            tr.appendChild(tdStatus);
            tr.appendChild(tdActions);
            ordersBodyEl.appendChild(tr);
        }
    }

    function renderAdminLog(entries) {
        adminLogEl.innerHTML = "";
        if (!entries || entries.length === 0) {
            adminLogEl.innerHTML = '<li class="muted">No activity recorded yet.</li>';
            return;
        }
        for (const msg of [...entries].reverse()) {
            const li = document.createElement("li");
            li.textContent = msg;
            adminLogEl.appendChild(li);
        }
    }

    function renderCatalog(products) {
        catalogBodyEl.innerHTML = "";
        if (!products || products.length === 0) {
            catalogBodyEl.innerHTML = '<tr><td colspan="5" class="muted center-cell">No products in catalog.</td></tr>';
            return;
        }
        for (const p of products) {
            const tr = document.createElement("tr");

            const tdId = document.createElement("td");
            tdId.className = "mono";
            tdId.textContent = `#${p.id}`;

            const tdName = document.createElement("td");
            tdName.textContent = p.name;

            const tdCat = document.createElement("td");
            tdCat.className = "muted";
            tdCat.textContent = p.category || "General";

            const tdPrice = document.createElement("td");
            tdPrice.className = "num";
            tdPrice.textContent = formatEgp(p.price);

            const tdAction = document.createElement("td");
            const removeBtn = document.createElement("button");
            removeBtn.type = "button";
            removeBtn.className = "btn-danger-ghost";
            removeBtn.textContent = "Remove";
            removeBtn.addEventListener("click", () => handleDeleteProduct(p.id, p.name));
            tdAction.appendChild(removeBtn);

            tr.appendChild(tdId);
            tr.appendChild(tdName);
            tr.appendChild(tdCat);
            tr.appendChild(tdPrice);
            tr.appendChild(tdAction);
            catalogBodyEl.appendChild(tr);
        }
    }

    async function handleDeleteProduct(productId, productName) {
        catalogStatusMsgEl.textContent = `Removing "${productName}"...`;
        try {
            const res = await fetch(`/api/admin/products/${productId}`, {
                method: "DELETE"
            });
            const data = await res.json();
            if (!res.ok) {
                catalogStatusMsgEl.textContent = data.error || "Failed to remove product.";
                return;
            }
            catalogStatusMsgEl.textContent = `Product "${productName}" removed from catalog.`;
            await Promise.all([loadCatalog(), loadAdminData()]);
        } catch {
            catalogStatusMsgEl.textContent = "Network error removing product.";
        }
    }

    async function loadCatalog() {
        try {
            const res = await fetch("/api/products");
            const data = await res.json();
            renderCatalog(data || []);
        } catch {
            catalogStatusMsgEl.textContent = "Unable to load catalog.";
        }
    }

    async function handleAddProduct(e) {
        e.preventDefault();
        const nameInput = document.getElementById("prod-name");
        const catInput = document.getElementById("prod-category");
        const priceInput = document.getElementById("prod-price");

        const name = nameInput.value.trim();
        const category = catInput.value.trim();
        const price = parseFloat(priceInput.value);

        if (!name || Number.isNaN(price) || price <= 0) {
            catalogStatusMsgEl.textContent = "Enter a valid product name and positive price.";
            return;
        }

        catalogStatusMsgEl.textContent = "Adding product...";
        try {
            const res = await fetch("/api/admin/products", {
                method: "POST",
                headers: { "Content-Type": "application/json" },
                body: JSON.stringify({ name, category, price })
            });
            const data = await res.json();
            if (!res.ok) {
                catalogStatusMsgEl.textContent = data.error || "Failed to add product.";
                return;
            }
            addProductForm.reset();
            catalogStatusMsgEl.textContent = `Product "${data.name}" added to catalog.`;
            await Promise.all([loadCatalog(), loadAdminData()]);
        } catch {
            catalogStatusMsgEl.textContent = "Network error adding product.";
        }
    }

    async function loadAdminData() {
        try {
            const res = await fetch("/api/admin/orders");
            const data = await res.json();
            renderAdminOrders(data.orders || []);
            renderAdminLog(data.adminLog || []);
        } catch {
            adminStatusMsgEl.textContent = "Unable to load admin data.";
        }
    }

    addProductForm.addEventListener("submit", handleAddProduct);
    adminRefreshBtn.addEventListener("click", () => {
        loadAdminData();
        loadCatalog();
    });
    adminLogoutBtn.addEventListener("click", () => {
        localStorage.removeItem("novatech_user");
        window.location.href = "/";
    });

    loadAdminData();
    loadCatalog();
}
